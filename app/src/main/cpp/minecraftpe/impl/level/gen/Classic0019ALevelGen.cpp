#include <level/gen/Classic0019ALevelGen.hpp>
#include <level/gen/NoiseMap.hpp>
#include <util/JavaRandom.hpp>
#include <math.h>
#include <stddef.h>
#include <vector>

#if defined(__clang__)
//Java does not fuse a * b + c into a single rounding, and the noise and the caves mix float and double on purpose.
//Keep the compiler from fusing them either, so every operation rounds the same way as in LevelGen.java.
#pragma clang fp contract(off)
#elif defined(__GNUC__)
#pragma GCC optimize("fp-contract=off")
#endif

//Math.PI of Java
static const double JAVA_PI = 3.141592653589793;

namespace {

//(int) of a double, as Java does it: NaN is 0, and the values out of the range of int saturate. It truncates toward zero.
int32_t javaInt(double v) {
	if(v != v) return 0;
	if(v >= 2147483647.0) return 2147483647;
	if(v <= -2147483648.0) return (-2147483647 - 1);
	return (int32_t)v;
}

//Math.max(double, double) of Java, for values that are not NaN
double javaMax(double a, double b) {
	return a >= b ? a : b;
}

//level/levelgen/synth/ImprovedNoise.java, line by line. Only x and y are used: the original always gives z = 0 here.
struct ImprovedNoise {
	int32_t p[512];

	//ImprovedNoise(Random): the permutation is shuffled with the Random. Every entry is copied to the second half right after it
	//is swapped, so the second half can keep an older value than the first one, as in the original.
	void init(JavaRandom& random) {
		for(int32_t i = 0; i < 256; ++i) p[i] = i;
		for(int32_t i = 0; i < 256; ++i) {
			int32_t j = random.nextInt(256 - i) + i;
			int32_t t = p[i];
			p[i] = p[j];
			p[j] = t;
			p[i + 256] = p[i];
		}
	}

	static double fade(double t) {
		return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
	}

	static double lerp(double t, double a, double b) {
		return a + t * (b - a);
	}

	static double grad(int32_t hash, double x, double y, double z) {
		hash &= 15;
		double u = hash < 8 ? x : y;
		double v = hash < 4 ? y : (hash != 12 && hash != 14 ? z : x);
		return ((hash & 1) == 0 ? u : -u) + ((hash & 2) == 0 ? v : -v);
	}

	double getValue(double x, double y) const {
		int32_t X = (int32_t)floor(x) & 255;
		int32_t Y = (int32_t)floor(y) & 255;
		int32_t Z = (int32_t)floor(0.0) & 255;
		x -= floor(x);
		y -= floor(y);
		double z = 0.0 - floor(0.0);

		double u = fade(x);
		double v = fade(y);
		double w = fade(z);

		int32_t A = p[X] + Y;
		int32_t AA = p[A] + Z;
		int32_t AB = p[A + 1] + Z;
		int32_t B = p[X + 1] + Y;
		int32_t BA = p[B] + Z;
		int32_t BB = p[B + 1] + Z;

		return lerp(w,
			lerp(v,
				lerp(u, grad(p[AA], x, y, z), grad(p[BA], x - 1.0, y, z)),
				lerp(u, grad(p[AB], x, y - 1.0, z), grad(p[BB], x - 1.0, y - 1.0, z))),
			lerp(v,
				lerp(u, grad(p[AA + 1], x, y, z - 1.0), grad(p[BA + 1], x - 1.0, y, z - 1.0)),
				lerp(u, grad(p[AB + 1], x, y - 1.0, z - 1.0), grad(p[BB + 1], x - 1.0, y - 1.0, z - 1.0))));
	}
};

//level/levelgen/synth/PerlinNoise.java: eight octaves of ImprovedNoise, made in order with the same Random
struct PerlinNoise {
	ImprovedNoise noiseLevels[8];

	void init(JavaRandom& random) {
		for(int32_t i = 0; i < 8; ++i) {
			noiseLevels[i].init(random);
		}
	}

	double getValue(double x, double y) const {
		double sum = 0.0;
		double scale = 1.0;
		for(int32_t i = 0; i < 8; ++i) {
			sum += noiseLevels[i].getValue(x / scale, y / scale) * scale;
			scale *= 2.0;
		}
		return sum;
	}
};

//level/levelgen/synth/Distort.java. In "new Distort(source, distort)" the source is made first, and then the distort.
struct Distort {
	PerlinNoise source;
	PerlinNoise distort;

	void init(JavaRandom& random) {
		source.init(random);
		distort.init(random);
	}

	double getValue(double x, double y) const {
		return source.getValue(x + distort.getValue(x, y), y);
	}
};

//The fields of LevelGen that the generator uses: its size, its blocks, its Random, its heightmap and its stack of coordinates.
//Every method is the one of LevelGen.java with the same name, line by line.
struct Classic0019AGen {
	enum {
		COORDS_LENGTH = 1048576	//new int[1048576] of LevelGen
	};

	int32_t width;			//LevelGen.width:  X size
	int32_t height;			//LevelGen.height: Z size
	int32_t depth;			//LevelGen.depth:  Y size, always 64
	uint8_t* blocks;		//blocks[(y * height + z) * width + x]
	JavaRandom random;		//LevelGen.random: the same Random for every step, in the order of generateLevel()
	//LevelGen.coords: the packed coordinates that the flood fill still has to visit. It is a stack: the last one pushed is the next
	//one taken. The original keeps it in arrays of 1048576 entries and puts a full one aside when it needs another, and that is
	//done here too (see floodFillLiquid()).
	std::vector<int32_t> coords;
	//The heightmap of the columns (var11 of generateLevel()): Eroding and Soiling change it, Growing and Planting read it
	std::vector<int32_t> heights;
	int32_t wBits;			//Level.floodFillLiquid: the bits that pack x. The smallest bit count with 1 << wBits >= width
	int32_t hBits;			//the bits that pack z: the smallest bit count with 1 << hBits >= height

	Classic0019AGen(int32_t width, int32_t height, uint8_t* blocks, int64_t seed)
		: width(width), height(height), depth(Classic0019ALevelGen::DEPTH), blocks(blocks), random(seed),
		  coords(COORDS_LENGTH), heights((size_t)width * (size_t)height) {
		//for(wBits = 1; 1 << wBits < this.width; ++wBits) { }
		this->wBits = 1;
		while((1 << this->wBits) < this->width) {
			++this->wBits;
		}
		//while(1 << hBits < this.height) ++hBits;
		this->hBits = 1;
		while((1 << this->hBits) < this->height) {
			++this->hBits;
		}
	}

	//Index of the block (x, y, z) in blocks[], the layout of LevelGen.java
	int32_t index(int32_t x, int32_t y, int32_t z) const {
		return (y * this->height + z) * this->width + x;
	}

	void raise();
	void erode();
	void soil();
	void carve();
	void carveTunnels(uint8_t ore, int32_t chance);
	void addWater();
	void addLava();
	void addBeaches();
	void plantTrees();
	void floodFillLiquid(int32_t x, int32_t y, int32_t z, int32_t tt);
};

//Raising in generateLevel(): two Distort maps and one PerlinNoise give the height of every column.
void Classic0019AGen::raise() {
	Distort var8;
	var8.init(this->random);
	Distort var9;
	var9.init(this->random);
	PerlinNoise var10;
	var10.init(this->random);

	const float var6 = 1.3F;
	for(int32_t x = 0; x < this->width; ++x) {
		for(int32_t z = 0; z < this->height; ++z) {
			double var15 = var8.getValue((double)((float)x * var6), (double)((float)z * var6)) / 8.0 - 8.0;
			double var17 = var9.getValue((double)((float)x * var6), (double)((float)z * var6)) / 6.0 + 6.0;
			double var19 = var10.getValue((double)x, (double)z) / 8.0;
			if(var19 > 0.0) {
				var17 = var15;
			}

			double var21 = javaMax(var15, var17) / 2.0;
			if(var21 < 0.0) {
				//0.0.19a: a negative height is multiplied by 0.8 (not divided by 2 as in the versions before it)
				var21 *= 0.8;
			}

			this->heights[x + z * this->width] = javaInt(var21);
		}
	}
}

//Eroding in generateLevel(): two more Distort maps make some of the columns higher or lower.
void Classic0019AGen::erode() {
	Distort var9;
	var9.init(this->random);
	Distort var40;
	var40.init(this->random);

	for(int32_t x = 0; x < this->width; ++x) {
		for(int32_t z = 0; z < this->height; ++z) {
			double var45 = var9.getValue((double)(x << 1), (double)(z << 1)) / 8.0;
			int32_t var46 = var40.getValue((double)(x << 1), (double)(z << 1)) > 0.0 ? 1 : 0;
			if(var45 > 2.0) {
				int32_t idx = x + z * this->width;
				int32_t var16 = this->heights[idx];
				//((var16 - var46) / 2 << 1) + var46 of the original. "* 2" is the same shift, without shifting a negative value
				var16 = ((var16 - var46) / 2) * 2 + var46;
				this->heights[idx] = var16;
			}
		}
	}
}

//Soiling in generateLevel(): the rock and the dirt of every column. The top of the dirt is the height of the column, and the
//top of the rock is a little above or below it, given by a PerlinNoise.
void Classic0019AGen::soil() {
	PerlinNoise var33;
	var33.init(this->random);

	for(int32_t x = 0; x < this->width; ++x) {
		for(int32_t z = 0; z < this->height; ++z) {
			int32_t var46 = javaInt(var33.getValue((double)x, (double)z) / 24.0) - 4;
			int32_t idx = x + z * this->width;
			int32_t var16 = this->heights[idx] + this->depth / 2;
			int32_t var50 = var16 + var46;
			this->heights[idx] = var16 >= var50 ? var16 : var50;

			for(int32_t y = 0; y < this->depth; ++y) {
				int32_t var20 = 0;
				if(y <= var16) {
					var20 = CLASSIC_0019A_TILE_DIRT;
				}
				if(y <= var50) {
					var20 = CLASSIC_0019A_TILE_ROCK;
				}
				this->blocks[this->index(x, y, z)] = (uint8_t)var20;
			}
		}
	}
}

//Carving in generateLevel(): worms that turn the rock they pass through into air. The number of worms is the volume of the
//level divided by 256 * 64. In 0.0.19a each step of a worm carves a blob only with a 70% chance (nextFloat() >= 0.3F), and
//the blob is placed with three more random offsets.
void Classic0019AGen::carve() {
	int32_t w = this->width;
	int32_t h = this->height;
	int32_t d = this->depth;
	int32_t count = w * h * d / 256 / 64;

	for(int32_t i = 0; i < count; ++i) {
		//var47 is X, var48 is Y (the depth) and var51 is Z, drawn in that order
		float var47 = this->random.nextFloat() * (float)w;
		float var48 = this->random.nextFloat() * (float)d;
		float var51 = this->random.nextFloat() * (float)h;
		//(int)((this.random.nextFloat() + this.random.nextFloat()) * 75.0F): the first draw is the left operand
		float lengthA = this->random.nextFloat();
		float lengthB = this->random.nextFloat();
		int32_t var18 = javaInt((double)((lengthA + lengthB) * 75.0F));
		float var53 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float var54 = 0.0F;
		float var55 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float var22 = 0.0F;

		for(int32_t var7 = 0; var7 < var18; ++var7) {
			var47 = (float)((double)var47 + sin((double)var53) * cos((double)var55));
			var51 = (float)((double)var51 + cos((double)var53) * cos((double)var55));
			var48 = (float)((double)var48 + sin((double)var55));
			var53 += var54 * 0.2F;
			var54 *= 0.9F;
			float first = this->random.nextFloat();
			float second = this->random.nextFloat();
			var54 += first - second;
			var55 += var22 * 0.5F;
			var55 *= 0.5F;
			var22 *= 0.9F;
			first = this->random.nextFloat();
			second = this->random.nextFloat();
			var22 += first - second;

			//The chance of this step: 70% of the steps carve a blob
			if(this->random.nextFloat() >= 0.3F) {
				//Each offset is drawn in order: X, then Y, then Z
				float var36 = var47 + this->random.nextFloat() * 4.0F - 2.0F;
				float var41 = var48 + this->random.nextFloat() * 4.0F - 2.0F;
				float var12 = var51 + this->random.nextFloat() * 4.0F - 2.0F;
				float var23 = (float)(sin((double)var7 * JAVA_PI / (double)var18) * 2.5 + 1.0);

				//The bounds of the blob, as the original computes them in its loops
				int32_t x0 = javaInt((double)(var36 - var23));
				int32_t x1 = javaInt((double)(var36 + var23));
				int32_t y0 = javaInt((double)(var41 - var23));
				int32_t y1 = javaInt((double)(var41 + var23));
				int32_t z0 = javaInt((double)(var12 - var23));
				int32_t z1 = javaInt((double)(var12 + var23));
				for(int32_t x = x0; x <= x1; ++x) {
					for(int32_t y = y0; y <= y1; ++y) {
						for(int32_t z = z0; z <= z1; ++z) {
							float var27 = (float)x - var36;
							float var28 = (float)y - var41;
							float var29 = (float)z - var12;
							var27 = var27 * var27 + var28 * var28 * 2.0F + var29 * var29;
							if(var27 < var23 * var23 && x >= 1 && y >= 1 && z >= 1 && x < w - 1 && y < d - 1 && z < h - 1) {
								int32_t i2 = this->index(x, y, z);
								if(this->blocks[i2] == CLASSIC_0019A_TILE_ROCK) {
									this->blocks[i2] = CLASSIC_0019A_TILE_AIR;
								}
							}
						}
					}
				}
			}
		}
	}
}

//carveTunnels(id, chance) of LevelGen.java: worms of an ore that turn the rock they pass through into that ore. The number of
//worms is "chance" percent of the number of worms of the caves. Unlike the caves, every step of these worms carves.
void Classic0019AGen::carveTunnels(uint8_t ore, int32_t chance) {
	int32_t w = this->width;
	int32_t h = this->height;
	int32_t d = this->depth;
	int32_t count = w * h * d / 256 / 64 * chance / 100;

	for(int32_t i = 0; i < count; ++i) {
		float var9 = this->random.nextFloat() * (float)w;
		float var10 = this->random.nextFloat() * (float)d;
		float var11 = this->random.nextFloat() * (float)h;
		//(int)((this.random.nextFloat() + this.random.nextFloat()) * 75.0F * (float)var2 / 100.0F): the first draw is the left operand
		float lengthA = this->random.nextFloat();
		float lengthB = this->random.nextFloat();
		int32_t var12 = javaInt((double)((lengthA + lengthB) * 75.0F * (float)chance / 100.0F));
		float var13 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float var14 = 0.0F;
		float var15 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float var16 = 0.0F;

		for(int32_t var17 = 0; var17 < var12; ++var17) {
			var9 = (float)((double)var9 + sin((double)var13) * cos((double)var15));
			var11 = (float)((double)var11 + cos((double)var13) * cos((double)var15));
			var10 = (float)((double)var10 + sin((double)var15));
			var13 += var14 * 0.2F;
			var14 *= 0.9F;
			float first = this->random.nextFloat();
			float second = this->random.nextFloat();
			var14 += first - second;
			var15 += var16 * 0.5F;
			var15 *= 0.5F;
			var16 *= 0.9F;
			first = this->random.nextFloat();
			second = this->random.nextFloat();
			var16 += first - second;
			float var18 = (float)(sin((double)var17 * JAVA_PI / (double)var12) * (double)chance / 100.0 + 1.0);

			int32_t x0 = javaInt((double)(var9 - var18));
			int32_t x1 = javaInt((double)(var9 + var18));
			int32_t y0 = javaInt((double)(var10 - var18));
			int32_t y1 = javaInt((double)(var10 + var18));
			int32_t z0 = javaInt((double)(var11 - var18));
			int32_t z1 = javaInt((double)(var11 + var18));
			for(int32_t var19 = x0; var19 <= x1; ++var19) {
				for(int32_t var20 = y0; var20 <= y1; ++var20) {
					for(int32_t var21 = z0; var21 <= z1; ++var21) {
						float var22 = (float)var19 - var9;
						float var23 = (float)var20 - var10;
						float var24 = (float)var21 - var11;
						var22 = var22 * var22 + var23 * var23 * 2.0F + var24 * var24;
						if(var22 < var18 * var18 && var19 >= 1 && var20 >= 1 && var21 >= 1 && var19 < w - 1 && var20 < d - 1 && var21 < h - 1) {
							int32_t i2 = (var20 * h + var21) * w + var19;
							if(this->blocks[i2] == CLASSIC_0019A_TILE_ROCK) {
								this->blocks[i2] = ore;
							}
						}
					}
				}
			}
		}
	}
}

//Watering in generateLevel(): still water on the sea level (y = 31) from the edges, and from random points of it.
void Classic0019AGen::addWater() {
	const int32_t seaLevel = this->depth / 2 - 1;

	for(int32_t x = 0; x < this->width; ++x) {
		this->floodFillLiquid(x, seaLevel, 0, CLASSIC_0019A_TILE_CALM_WATER);
		this->floodFillLiquid(x, seaLevel, this->height - 1, CLASSIC_0019A_TILE_CALM_WATER);
	}

	for(int32_t z = 0; z < this->height; ++z) {
		this->floodFillLiquid(0, seaLevel, z, CLASSIC_0019A_TILE_CALM_WATER);
		this->floodFillLiquid(this->width - 1, seaLevel, z, CLASSIC_0019A_TILE_CALM_WATER);
	}

	int32_t drops = this->width * this->height / 200;
	for(int32_t i = 0; i < drops; ++i) {
		int32_t x = this->random.nextInt(this->width);
		int32_t y = this->depth / 2 - 1 - this->random.nextInt(3);
		int32_t z = this->random.nextInt(this->height);
		if(this->blocks[this->index(x, y, z)] == 0) {
			this->floodFillLiquid(x, y, z, CLASSIC_0019A_TILE_CALM_WATER);
		}
	}
}

//Melting in generateLevel() (addLava): still lava from random points of the lower half of the level.
void Classic0019AGen::addLava() {
	int32_t count = this->width * this->height * this->depth / 10000;

	for(int32_t i = 0; i < count; ++i) {
		int32_t x = this->random.nextInt(this->width);
		int32_t y = this->random.nextInt(this->depth / 2 - 4);
		int32_t z = this->random.nextInt(this->height);
		if(this->blocks[this->index(x, y, z)] == 0) {
			this->floodFillLiquid(x, y, z, CLASSIC_0019A_TILE_CALM_LAVA);
		}
	}
}

//addBeaches(heightMap) of LevelGen.java ("Growing.."): the top block of each column becomes grass, or sand where the two noise
//maps say so, when the block above it is air. When the block above it is water, the top block becomes gravel, where the second
//noise map says so, as in the original.
void Classic0019AGen::addBeaches() {
	PerlinNoise var5;
	var5.init(this->random);
	PerlinNoise var6;
	var6.init(this->random);

	for(int32_t x = 0; x < this->width; ++x) {
		for(int32_t z = 0; z < this->height; ++z) {
			bool_t var9 = var5.getValue((double)x, (double)z) > 8.0;
			bool_t var10 = var6.getValue((double)x, (double)z) > 12.0;
			int32_t var11 = this->heights[x + z * this->width];
			//The original reads the block above the top of the column, at y = var11 + 1. Outside of the 64 high level it would
			//throw, and that never happens with the heights that LevelGen.java makes (between 23 and 46 in the worlds checked),
			//so the column is left as it is.
			if(var11 < 0 || var11 + 1 >= this->depth) {
				continue;
			}
			int32_t var12 = this->index(x, var11, z);
			int32_t var13 = this->blocks[this->index(x, var11 + 1, z)];
			if((var13 == CLASSIC_0019A_TILE_WATER || var13 == CLASSIC_0019A_TILE_CALM_WATER) && var11 <= this->depth / 2 - 1 && var10) {
				this->blocks[var12] = (uint8_t)CLASSIC_0019A_TILE_GRAVEL;
			}

			if(var13 == 0) {
				int32_t var14 = CLASSIC_0019A_TILE_GRASS;
				if(var11 <= this->depth / 2 - 1 && var9) {
					var14 = CLASSIC_0019A_TILE_SAND;
				}

				this->blocks[var12] = (uint8_t)var14;
			}
		}
	}
}

//plantTrees(heightMap) of LevelGen.java ("Planting.."): tries random walks of 20 steps from random points, and plants a tree
//where the walk reaches grass with room for it. The trunk is 4 to 6 blocks high. Its leaves are four layers: the two bottom
//ones are 5 x 5 and the two top ones are 3 x 3. The corners of every layer are placed at random, except those of the top
//layer, which has none. The random numbers are drawn in the same order as in the original.
void Classic0019AGen::plantTrees() {
	int32_t w = this->width;
	int32_t h = this->height;
	int32_t d = this->depth;
	int32_t count = w * h / 4000;

	for(int32_t i = 0; i < count; ++i) {
		int32_t startX = this->random.nextInt(w);
		int32_t startZ = this->random.nextInt(h);

		for(int32_t walk = 0; walk < 20; ++walk) {
			int32_t var8 = startX;
			int32_t var9 = startZ;

			for(int32_t step = 0; step < 20; ++step) {
				//var8 += random.nextInt(6) - random.nextInt(6): the first draw is the left operand
				int32_t dx1 = this->random.nextInt(6);
				int32_t dx2 = this->random.nextInt(6);
				var8 += dx1 - dx2;
				int32_t dz1 = this->random.nextInt(6);
				int32_t dz2 = this->random.nextInt(6);
				var9 += dz1 - dz2;

				if(var8 >= 0 && var9 >= 0 && var8 < w && var9 < h) {
					int32_t var11 = this->heights[var8 + var9 * w] + 1;
					int32_t var12 = this->random.nextInt(3) + 4;
					bool_t var13 = 1;

					//The space the tree needs has to be air, and inside of the level
					for(int32_t var14 = var11; var14 <= var11 + 1 + var12; ++var14) {
						int32_t var15 = 1;
						if(var14 >= var11 + 1 + var12 - 2) {
							var15 = 2;
						}

						for(int32_t var16 = var8 - var15; var16 <= var8 + var15 && var13; ++var16) {
							for(int32_t var17 = var9 - var15; var17 <= var9 + var15 && var13; ++var17) {
								if(var16 >= 0 && var14 >= 0 && var17 >= 0 && var16 < w && var14 < d && var17 < h) {
									int32_t var18 = this->blocks[(var14 * h + var17) * w + var16];
									if(var18 != 0) {
										var13 = 0;
									}
								} else {
									var13 = 0;
								}
							}
						}
					}

					if(var13) {
						int32_t var14 = (var11 * h + var9) * w + var8;
						//The block under the trunk, which has to be grass (its index is -1 when the column is below the level)
						int32_t under = (var11 - 1) * h * w + var9 * w + var8;
						int32_t var22 = (var11 >= 1 && var11 - 1 < d) ? this->blocks[under] : 0;
						if(var22 == CLASSIC_0019A_TILE_GRASS && var11 < d - var12 - 1) {
							//The block under the trunk becomes dirt
							this->blocks[var14 - 1 * w * h] = (uint8_t)CLASSIC_0019A_TILE_DIRT;

							//The leaves. "var17" is the layer relative to the top of the trunk, and the radius of a layer is
							//1 - var17 / 2 (Java's division truncates toward zero, as C's does). Leaves on the corners of a
							//layer are only placed with a random chance, except in the top layer, which has no corners.
							for(int32_t var16 = var11 - 3 + var12; var16 <= var11 + var12; ++var16) {
								int32_t var17 = var16 - (var11 + var12);
								int32_t var18 = 1 - var17 / 2;

								for(int32_t var21 = var8 - var18; var21 <= var8 + var18; ++var21) {
									int32_t dX = var21 - var8;

									for(int32_t var19 = var9 - var18; var19 <= var9 + var18; ++var19) {
										int32_t dZ = var19 - var9;
										int32_t absX = dX < 0 ? -dX : dX;	//Math.abs(var22)
										int32_t absZ = dZ < 0 ? -dZ : dZ;	//Math.abs(var20)
										if(absX != var18 || absZ != var18 || (this->random.nextInt(2) != 0 && var17 != 0)) {
											//The index is the one of the flat array, as in the original (a leaf next to the edge of
											//the level is written at the index that the flat array gives it)
											int32_t leafIndex = (var16 * h + var19) * w + var21;
											if(leafIndex >= 0 && leafIndex < w * h * d) {
												this->blocks[leafIndex] = (uint8_t)CLASSIC_0019A_TILE_LEAF;
											}
										}
									}
								}
							}

							//The trunk, placed after the leaves, so it is not covered by them
							for(int32_t var16 = 0; var16 < var12; ++var16) {
								this->blocks[var14 + var16 * w * h] = (uint8_t)CLASSIC_0019A_TILE_LOG;
							}
						}
					}
				}
			}
		}
	}
}

//floodFillLiquid(x, y, z, source, tt) of LevelGen.java, line by line, with the source being air (the original tests every
//block against 0). It fills with "tt" the air that can be reached from (x, y, z): the run of the same row (x), the blocks next
//to it on z and the blocks below it. The coordinates to visit are kept in a stack made of arrays of 1048576 entries, like the
//original does: when the current array is full it is put aside, and it is taken back when the stack gets to its last entry.
//The coordinates are packed with the bits of the width and of the height of the level.
void Classic0019AGen::floodFillLiquid(int32_t x, int32_t y, int32_t z, int32_t tt) {
	uint8_t target = (uint8_t)tt;				//byte var20 = (byte)var5
	std::vector<std::vector<int32_t> > coordBuffer;	//ArrayList var21: the full arrays that were put aside by this call
	int32_t hMask = this->height - 1;			//var9
	int32_t wMask = this->width - 1;			//var10
	int32_t upStep = this->width * this->height;	//var1, the distance between two layers

	//this.coords[0] = ((y << hBits) + z << wBits) + x, and the stack has one entry
	int32_t top = 1;							//var22
	this->coords[0] = (((y << this->hBits) + z) << this->wBits) + x;

	//this.coords[var22++] = value: after putting aside the full array (var22 == this.coords.length)
	auto push = [&](int32_t value) {
		if(top == (int32_t)this->coords.size()) {
			coordBuffer.push_back(std::vector<int32_t>());
			coordBuffer.back().swap(this->coords);
			this->coords.assign(COORDS_LENGTH, 0);
			top = 0;
		}
		this->coords[top++] = value;
	};

	while(top > 0) {
		--top;
		int32_t cl = this->coords[top];		//var2
		if(top == 0 && !coordBuffer.empty()) {
			//IT HAPPENED!: the stack is empty, so the array that was put aside is taken back
			this->coords.swap(coordBuffer.back());
			coordBuffer.pop_back();
			top = (int32_t)this->coords.size();
		}

		int32_t z0 = (cl >> this->wBits) & hMask;		//var3
		int32_t y0 = cl >> (this->wBits + this->hBits);	//var11
		int32_t x0 = cl & wMask;						//var12

		//The run of air that contains cl: it starts at x0 and ends at x1 (excluded)
		int32_t x1 = x0;								//var15
		for(; x0 > 0 && this->blocks[cl - 1] == 0; --cl) {
			--x0;
		}
		while(x1 < this->width && this->blocks[cl + x1 - x0] == 0) {
			++x1;
		}

		bool_t lastNorth = 0;	//var23
		bool_t lastSouth = 0;	//var24
		bool_t lastBelow = 0;	//var18

		for(int32_t xx = x0; xx < x1; ++xx) {
			this->blocks[cl] = target;

			if(z0 > 0) {
				bool_t airNorth = this->blocks[cl - this->width] == 0;	//var19
				if(airNorth && !lastNorth) {
					push(cl - this->width);
				}
				lastNorth = airNorth;
			}

			if(z0 < this->height - 1) {
				bool_t airSouth = this->blocks[cl + this->width] == 0;
				if(airSouth && !lastSouth) {
					push(cl + this->width);
				}
				lastSouth = airSouth;
			}

			if(y0 > 0) {
				uint8_t below = this->blocks[cl - upStep];	//var25
				//Lava that floods the water under it turns that water into rock
				if((target == CLASSIC_0019A_TILE_LAVA || target == CLASSIC_0019A_TILE_CALM_LAVA) &&
					(below == CLASSIC_0019A_TILE_WATER || below == CLASSIC_0019A_TILE_CALM_WATER)) {
					this->blocks[cl - upStep] = (uint8_t)CLASSIC_0019A_TILE_ROCK;
				}

				bool_t airBelow = below == 0;
				if(airBelow && !lastBelow) {
					push(cl - upStep);
				}
				lastBelow = airBelow;
			}

			++cl;
		}
	}
}

} //namespace

//generateLevel(name, width, height, depth) of LevelGen.java of Minecraft Classic 0.0.19a, line by line. The original does its
//steps in this order, all of them with one Random.
void Classic0019ALevelGen::generateLevel(int32_t width, int32_t height, int32_t seed, uint8_t* blocks) {
	//LevelGen.random: seeded from the seed of the world
	Classic0019AGen gen(width, height, blocks, noiseSeed(seed, 0));
	gen.raise();
	gen.erode();
	gen.soil();
	gen.carve();
	gen.carveTunnels(CLASSIC_0019A_TILE_COAL_ORE, 90);
	gen.carveTunnels(CLASSIC_0019A_TILE_IRON_ORE, 70);
	gen.carveTunnels(CLASSIC_0019A_TILE_GOLD_ORE, 50);
	gen.addWater();
	gen.addLava();
	gen.addBeaches();
	gen.plantTrees();
}
