#include <level/gen/Classic0013A03LevelGen.hpp>
#include <level/gen/NoiseMap.hpp>
#include <util/JavaRandom.hpp>
#include <math.h>
#include <stddef.h>
#include <memory>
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

const int32_t AIR = CLASSIC_0013A03_TILE_AIR;
const int32_t ROCK = CLASSIC_0013A03_TILE_ROCK;
const int32_t GRASS = CLASSIC_0013A03_TILE_GRASS;
const int32_t DIRT = CLASSIC_0013A03_TILE_DIRT;
const int32_t WATER = CLASSIC_0013A03_TILE_WATER;
const int32_t CALM_WATER = CLASSIC_0013A03_TILE_CALM_WATER;
const int32_t LAVA = CLASSIC_0013A03_TILE_LAVA;
const int32_t CALM_LAVA = CLASSIC_0013A03_TILE_CALM_LAVA;

//level/levelgen/synth/ImprovedNoise.java, line by line. Only x and y are used: the original always gives z = 0 here.
struct ImprovedNoise {
	int32_t p[512];

	ImprovedNoise() {
		for(int32_t i = 0; i < 512; ++i) p[i] = 0;
	}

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

//level/levelgen/synth/PerlinNoise.java: eight octaves of ImprovedNoise
struct PerlinNoise {
	ImprovedNoise noiseLevels[8];

	//PerlinNoise(Random, 8): the eight octaves are made in order, with the same Random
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

//level/levelgen/synth/Distort.java
struct Distort {
	PerlinNoise source;
	PerlinNoise distort;

	//new Distort(new PerlinNoise(random, 8), new PerlinNoise(random, 8)): the source is made first
	void init(JavaRandom& random) {
		source.init(random);
		distort.init(random);
	}

	double getValue(double x, double y) const {
		return source.getValue(x + distort.getValue(x, y), y);
	}
};

//The fields of LevelGen that the generator uses: the blocks, its Random and the stack of the flood fill.
//Every method is the one of LevelGen.java with the same name, line by line.
struct Classic0013A03Gen {
	int32_t width;			//LevelGen.width: X size
	int32_t height;			//LevelGen.height: Z size
	int32_t depth;			//LevelGen.depth: Y size
	uint8_t* blocks;
	JavaRandom random;		//LevelGen.random: the same Random for the heights, the caves, the water and the lava
	//LevelGen.coords: the packed coordinates that the flood fill still has to visit. It is a stack: the last one pushed is the
	//next one taken. The original keeps it in arrays of 1048576 entries and puts a full one aside when it needs another, but
	//taking the entries in the same order gives the same result, so here it is one vector.
	std::vector<int32_t> coords;

	Classic0013A03Gen(int32_t width, int32_t height, int32_t depth, uint8_t* blocks, int64_t seed)
		: width(width), height(height), depth(depth), blocks(blocks), random(seed) {
	}

	void generate();
	void carve();
	void addWater();
	void addLava();
	void floodFillLiquid(int32_t x, int32_t y, int32_t z, int32_t tt);
};

//The first steps of LevelGen.generateLevel(): "Raising..", "Eroding..", "Soiling..". The Distort and Perlin maps are made in
//the same order as in the original, so the Random is used in the same order too.
void Classic0013A03Gen::generate() {
	//"Raising..": the height of the ground of every column (var11 in the original)
	std::vector<int32_t> heights((size_t)width * (size_t)height);
	{
		std::unique_ptr<Distort> var8(new Distort());
		var8->init(this->random);
		std::unique_ptr<Distort> var9(new Distort());
		var9->init(this->random);
		std::unique_ptr<PerlinNoise> var10(new PerlinNoise());
		var10->init(this->random);

		for(int32_t x = 0; x < this->width; ++x) {
			for(int32_t z = 0; z < this->height; ++z) {
				double var14 = var8->getValue((double)x, (double)z) / 8.0 - 8.0;
				double var16 = var9->getValue((double)x, (double)z) / 8.0 + 8.0;
				double var18 = var10->getValue((double)x, (double)z) / 8.0;
				if(var18 > 2.0) {
					var16 = var14;
				}

				//Math.max(var14, var16)
				double var20 = var14 >= var16 ? var14 : var16;
				var20 = (var20 * var20 * var20 / 100.0 + var20 * 3.0) / 8.0;
				heights[x + z * this->width] = (int32_t)var20;
			}
		}
	}

	//"Eroding..": some columns are made higher or lower. The heights are changed in place.
	{
		std::unique_ptr<Distort> var9(new Distort());
		var9->init(this->random);
		std::unique_ptr<Distort> var32(new Distort());
		var32->init(this->random);

		for(int32_t x = 0; x < this->width; ++x) {
			for(int32_t z = 0; z < this->height; ++z) {
				double var36 = var9->getValue((double)(x << 1), (double)(z << 1)) / 8.0;
				int32_t var15 = var32->getValue((double)(x << 1), (double)(z << 1)) > 0.0 ? 1 : 0;
				if(var36 > 2.0) {
					int32_t var41 = heights[x + z * this->width];
					//((var41 - var15) / 2 << 1) + var15. The shift is written as a multiplication: it is the same for negatives too
					var41 = (((var41 - var15) / 2) * 2) + var15;
					heights[x + z * this->width] = var41;
				}
			}
		}
	}

	//"Soiling..": the blocks of every column, from its height. The sea level (depth / 2 - 1) is only grass at the top.
	for(int32_t x = 0; x < this->width; ++x) {
		for(int32_t y = 0; y < this->depth; ++y) {
			for(int32_t z = 0; z < this->height; ++z) {
				int32_t index = (y * this->height + z) * this->width + x;
				int32_t var41 = heights[x + z * this->width] + this->depth / 2;
				int32_t var17 = var41 - 2;
				int32_t var44 = AIR;
				if(y == var41 && y >= this->depth / 2 - 1) {
					var44 = GRASS;
				} else if(y <= var41) {
					var44 = DIRT;
				}

				if(y <= var17) {
					var44 = ROCK;
				}

				this->blocks[index] = (uint8_t)var44;
			}
		}
	}
}

//"Carving..": the caves. Each one is a worm of random length that turns the rock it passes through into air.
void Classic0013A03Gen::carve() {
	int32_t count = this->width * this->height * this->depth / 256 / 64;

	for(int32_t i = 0; i < count; ++i) {
		//Every value is drawn in the order of the original, one statement at a time: Java evaluates operands from left to right
		float var38 = this->random.nextFloat() * (float)this->width;
		float var39 = this->random.nextFloat() * (float)this->depth;
		float var40 = this->random.nextFloat() * (float)this->height;
		float lengthBase = this->random.nextFloat();
		float lengthScale = this->random.nextFloat();
		int32_t var41 = (int32_t)(lengthBase + lengthScale * 150.0F);
		float var43 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float var45 = 0.0F;
		float var19 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float var46 = 0.0F;

		for(int32_t var21 = 0; var21 < var41; ++var21) {
			var38 = (float)((double)var38 + sin((double)var43) * cos((double)var19));
			var40 = (float)((double)var40 + cos((double)var43) * cos((double)var19));
			var39 = (float)((double)var39 + sin((double)var19));
			var43 += var45 * 0.2F;
			var45 *= 0.9F;
			float first = this->random.nextFloat();
			float second = this->random.nextFloat();
			var45 += first - second;
			var19 += var46 * 0.5F;
			var19 *= 0.5F;
			var46 *= 0.9F;
			first = this->random.nextFloat();
			second = this->random.nextFloat();
			var46 += first - second;

			float var26 = (float)(sin((double)var21 * JAVA_PI / (double)var41) * 2.5 + 1.0);

			for(int32_t var6 = (int32_t)(var38 - var26); var6 <= (int32_t)(var38 + var26); ++var6) {
				for(int32_t var7 = (int32_t)(var39 - var26); var7 <= (int32_t)(var39 + var26); ++var7) {
					for(int32_t var12 = (int32_t)(var40 - var26); var12 <= (int32_t)(var40 + var26); ++var12) {
						float var22 = (float)var6 - var38;
						float var23 = (float)var7 - var39;
						float var24 = (float)var12 - var40;
						var22 = var22 * var22 + var23 * var23 * 2.0F + var24 * var24;
						if(var22 < var26 * var26 && var6 >= 1 && var7 >= 1 && var12 >= 1 && var6 < this->width - 1 && var7 < this->depth - 1 && var12 < this->height - 1) {
							int32_t var47 = (var7 * this->height + var12) * this->width + var6;
							if(this->blocks[var47] == ROCK) {
								this->blocks[var47] = (uint8_t)AIR;
							}
						}
					}
				}
			}
		}
	}
}

//"Watering..": the sea. The flood fills start from the sea level at the four edges of the level, and from 327 random points.
void Classic0013A03Gen::addWater() {
	int32_t seaLevel = this->depth / 2 - 1;

	for(int32_t x = 0; x < this->width; ++x) {
		this->floodFillLiquid(x, seaLevel, 0, CALM_WATER);
		this->floodFillLiquid(x, seaLevel, this->height - 1, CALM_WATER);
	}

	for(int32_t z = 0; z < this->height; ++z) {
		this->floodFillLiquid(0, seaLevel, z, CALM_WATER);
		this->floodFillLiquid(this->width - 1, seaLevel, z, CALM_WATER);
	}

	int32_t count = this->width * this->height / 200;
	for(int32_t i = 0; i < count; ++i) {
		int32_t x = this->random.nextInt(this->width);
		int32_t y = this->depth / 2 - 1 - this->random.nextInt(3);
		int32_t z = this->random.nextInt(this->height);
		if(this->blocks[(y * this->height + z) * this->width + x] == 0) {
			this->floodFillLiquid(x, y, z, CALM_WATER);
		}
	}
}

//"Melting..": the lava. Random points of the lower half of the level that are air.
void Classic0013A03Gen::addLava() {
	int32_t count = this->width * this->height * this->depth / 10000;
	for(int32_t i = 0; i < count; ++i) {
		int32_t x = this->random.nextInt(this->width);
		int32_t y = this->random.nextInt(this->depth / 2 - 4);
		int32_t z = this->random.nextInt(this->height);
		if(this->blocks[(y * this->height + z) * this->width + x] == 0) {
			this->floodFillLiquid(x, y, z, CALM_LAVA);
		}
	}
}

//floodFillLiquid(x, y, z, source, tt) of LevelGen.java, line by line. The "source" argument of the original is not used, so it is
//not here. It fills with tt the air that can be reached from (x, y, z): the run of the same row, and the air next to that run on
//z and below it. The coordinates are packed with the bits of the width and of the height of the level.
void Classic0013A03Gen::floodFillLiquid(int32_t x, int32_t y, int32_t z, int32_t tt) {
	uint8_t target = (uint8_t)tt;		//byte var20 = (byte)var5
	int32_t wBits = 1;					//int var7 = 1; while(1 << var7 < width) ++var7
	while((1 << wBits) < this->width) {
		++wBits;
	}
	int32_t hBits = 1;					//while(1 << var8 < height) ++var8
	while((1 << hBits) < this->height) {
		++hBits;
	}
	int32_t hMask = this->height - 1;
	int32_t wMask = this->width - 1;
	int32_t upStep = this->width * this->height;	//var1 of the original, reused as the step from one y to the one below

	//this.coords[0] = ((var2 << var8) + var3 << var7) + var1
	this->coords.clear();
	this->coords.push_back((((y << hBits) + z) << wBits) + x);

	while(!this->coords.empty()) {
		//--var22; var2 = this.coords[var22]: the top of the stack
		int32_t cl = this->coords.back();
		this->coords.pop_back();

		int32_t z0 = (cl >> wBits) & hMask;		//var3 = var2 >> var7 & var9
		int32_t y0 = cl >> (wBits + hBits);		//var11 = var2 >> var7 + var8
		int32_t x0 = cl & wMask;					//var12 = var2 & var10

		//The run of air of this row, from its left end x0 to its right end x1 (exclusive)
		int32_t x1 = x0;							//var15 = var12
		for(; x0 > 0 && this->blocks[cl - 1] == 0; --cl) {
			--x0;
		}
		while(x1 < this->width && this->blocks[cl + x1 - x0] == 0) {
			++x1;
		}

		//var23, var24 and var18: whether the cell before this one, on that side, was air and was already put on the stack
		bool lastNorth = false;
		bool lastSouth = false;
		bool lastBelow = false;

		for(; x0 < x1; ++x0) {
			this->blocks[cl] = target;

			bool empty;
			if(z0 > 0) {
				empty = this->blocks[cl - this->width] == 0;
				if(empty && !lastNorth) {
					this->coords.push_back(cl - this->width);
				}
				lastNorth = empty;
			}

			if(z0 < this->height - 1) {
				empty = this->blocks[cl + this->width] == 0;
				if(empty && !lastSouth) {
					this->coords.push_back(cl + this->width);
				}
				lastSouth = empty;
			}

			if(y0 > 0) {
				uint8_t below = this->blocks[cl - upStep];	//byte var25
				//Lava that reaches water turns the water under it into rock
				if((target == LAVA || target == CALM_LAVA) && (below == WATER || below == CALM_WATER)) {
					this->blocks[cl - upStep] = (uint8_t)ROCK;
				}

				empty = below == 0;
				if(empty && !lastBelow) {
					this->coords.push_back(cl - upStep);
				}
				lastBelow = empty;
			}

			++cl;
		}
	}
}

}

//LevelGen.generateLevel(level, userName, 256, 256, 64) of Minecraft Classic 0.0.13a_03, line by line. The original does its
//steps in this order: "Raising..", "Eroding..", "Soiling..", "Carving..", "Watering..", "Melting..", all with the same Random.
void Classic0013A03LevelGen::generateLevel(int32_t seed, uint8_t* blocks) {
	//LevelGen.random: a java.util.Random seeded from the seed of the world
	Classic0013A03Gen gen(WIDTH, LENGTH, DEPTH, blocks, noiseSeed(seed, 0));
	gen.generate();
	gen.carve();
	gen.addWater();
	gen.addLava();
}
