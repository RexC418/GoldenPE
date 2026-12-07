#include <level/gen/Classic0024LevelGen.hpp>
#include <level/gen/NoiseMap.hpp>
#include <util/JavaRandom.hpp>
#include <math.h>
#include <stddef.h>
#include <vector>

#if defined(__clang__)
//Java does not fuse a * b + c into a single rounding, and the noise, the caves and the ores mix float and double on purpose.
//Keep the compiler from fusing them either, so every operation rounds the same way as in LevelGen.java.
#pragma clang fp contract(off)
#elif defined(__GNUC__)
#pragma GCC optimize("fp-contract=off")
#endif

//Math.PI of Java
static const double JAVA_PI = 3.141592653589793;

static int32_t iabs(int32_t v) {
	return v < 0 ? -v : v;
}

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

//level/levelgen/synth/PerlinNoise.java: as many octaves of ImprovedNoise as asked for, made in order with the same Random
//(LevelGen makes the octaves 8 and 6 of its maps).
struct PerlinNoise {
	std::vector<ImprovedNoise> noiseLevels;

	PerlinNoise(JavaRandom& random, int32_t levels) : noiseLevels((size_t)levels) {
		for(int32_t i = 0; i < levels; ++i) {
			noiseLevels[(size_t)i].init(random);
		}
	}

	double getValue(double x, double y) const {
		double sum = 0.0;
		double scale = 1.0;
		for(size_t i = 0; i < noiseLevels.size(); ++i) {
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

	Distort(JavaRandom& random, int32_t octaves) : source(random, octaves), distort(random, octaves) {
	}

	double getValue(double x, double y) const {
		return source.getValue(x + distort.getValue(x, y), y);
	}
};

//The liquid of Tile.getLiquidType() of the tiles the generator makes: Liquid.none, Liquid.water and Liquid.lava
enum Classic0024Liquid {
	LIQUID_NONE = 0,
	LIQUID_WATER = 1,
	LIQUID_LAVA = 2
};

Classic0024Liquid liquidOf(int32_t id) {
	if(id == CLASSIC_0024_TILE_WATER || id == CLASSIC_0024_TILE_CALM_WATER) return LIQUID_WATER;
	if(id == CLASSIC_0024_TILE_LAVA || id == CLASSIC_0024_TILE_CALM_LAVA) return LIQUID_LAVA;
	return LIQUID_NONE;
}

//The fields of LevelGen that the generator uses, and the part of Level that the trees use (blocks, getTile, setTile and the
//neighbor updates that setTile makes). Every method is the one of LevelGen.java or Level.java with the same name, line by line.
struct Classic0024Gen {
	enum {
		COORDS_LENGTH = 1048576,	//new int[1048576] of LevelGen
		DEPTH = Classic0024LevelGen::DEPTH,
		WATER_LEVEL = Classic0024LevelGen::WATER_LEVEL
	};

	int32_t width;		//LevelGen.width:  X size
	int32_t height;		//LevelGen.height: Z size
	int32_t depth;		//LevelGen.depth:  Y size, always 64
	int32_t waterLevel;	//LevelGen.waterLevel: 32
	uint8_t* blocks;	//blocks[(y * height + z) * width + x]
	JavaRandom random;	//LevelGen.random: the same Random for every step, in the order of generateLevel()
	JavaRandom levelRandom;	//Level.random: the Random that maybeGrowTree() uses for the shape of the trees
	//LevelGen.coords: the packed coordinates that the flood fill still has to visit. It is a stack: the last one pushed is the next
	//one taken. The original keeps it in arrays of 1048576 entries and puts a full one aside when it needs another.
	std::vector<int32_t> coords;
	std::vector<int32_t> heights;	//var11 of generateLevel(): the height of each column. Eroding and Soiling change it
	int32_t wBits;		//the bits that pack x in the flood fill: the smallest bit count with 1 << wBits >= width
	int32_t hBits;		//the bits that pack z: the smallest bit count with 1 << hBits >= height

	Classic0024Gen(int32_t width, int32_t height, uint8_t* blocks, int64_t levelSeed, int64_t treeSeed)
		: width(width), height(height), depth(Classic0024LevelGen::DEPTH), waterLevel(Classic0024LevelGen::WATER_LEVEL),
		  blocks(blocks), random(levelSeed), levelRandom(treeSeed), coords((size_t)COORDS_LENGTH),
		  heights((size_t)width * (size_t)height) {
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

	//Level.getTile(): the air outside of the level
	int32_t getTile(int32_t x, int32_t y, int32_t z) const {
		if(x < 0 || y < 0 || z < 0 || x >= this->width || y >= this->depth || z >= this->height) return 0;
		return blocks[this->index(x, y, z)];
	}

	//Level.getGroundLevel() = getWaterLevel() - 2.0F, and Level.getWaterLevel() = (float)waterLevel
	float groundLevel() const {
		return (float)this->waterLevel - 2.0F;
	}
	float waterLevelF() const {
		return (float)this->waterLevel;
	}

	//Level.setTileNoNeighborChange(): an air block that is put on the border of the level, between the ground level and the water
	//level, is water instead. Returns false when the block is already that id, which is when nothing changes.
	bool setTileNoNeighborChange(int32_t x, int32_t y, int32_t z, int32_t id) {
		if(x < 0 || y < 0 || z < 0 || x >= this->width || y >= this->depth || z >= this->height) return false;
		int32_t i = this->index(x, y, z);
		if(id == blocks[i]) return false;
		if(id == 0 && (x == 0 || z == 0 || x == this->width - 1 || z == this->height - 1) && (float)y >= this->groundLevel() &&
			(float)y < this->waterLevelF()) {
			id = CLASSIC_0024_TILE_WATER;
		}
		blocks[i] = (uint8_t)id;
		return true;
	}

	//Level.setTileNoUpdate(): the block changes, and no neighbor is told
	bool setTileNoUpdate(int32_t x, int32_t y, int32_t z, int32_t id) {
		if(x < 0 || y < 0 || z < 0 || x >= this->width || y >= this->depth || z >= this->height) return false;
		int32_t i = this->index(x, y, z);
		if(id == blocks[i]) return false;
		blocks[i] = (uint8_t)id;
		return true;
	}

	//Level.setTile(): the block changes, and then its six neighbors are told
	void setTile(int32_t x, int32_t y, int32_t z, int32_t id) {
		if(this->setTileNoNeighborChange(x, y, z, id)) {
			this->updateNeighborsAt(x, y, z, id);
		}
	}

	//Level.updateNeighborsAt(): the west, east, south, north, below and above neighbors, in this order
	void updateNeighborsAt(int32_t x, int32_t y, int32_t z, int32_t id) {
		this->neighborChanged(x - 1, y, z, id);
		this->neighborChanged(x + 1, y, z, id);
		this->neighborChanged(x, y - 1, z, id);
		this->neighborChanged(x, y + 1, z, id);
		this->neighborChanged(x, y, z - 1, id);
		this->neighborChanged(x, y, z + 1, id);
	}

	//Level.neighborChanged(): calls the neighborChanged() of the tile at (x, y, z). Only the tiles that change blocks when they
	//are told something are here: sand and gravel (FallingTile), the moving liquids (LiquidTile) and the still ones
	//(CalmLiquidTile). The rest of the tiles do nothing in this method.
	void neighborChanged(int32_t x, int32_t y, int32_t z, int32_t changed) {
		if(x < 0 || y < 0 || z < 0 || x >= this->width || y >= this->depth || z >= this->height) return;
		int32_t tile = blocks[this->index(x, y, z)];
		if(tile == CLASSIC_0024_TILE_SAND || tile == CLASSIC_0024_TILE_GRAVEL) {
			//FallingTile.neighborChanged()
			this->tryToFall(x, y, z);
		} else if(tile == CLASSIC_0024_TILE_WATER || tile == CLASSIC_0024_TILE_LAVA) {
			//LiquidTile.neighborChanged(): water and lava next to each other make rock. The ticks it schedules do nothing here,
			//because the generated level keeps no tick list.
			Classic0024Liquid self = liquidOf(tile);
			Classic0024Liquid other = liquidOf(changed);
			if(changed != 0 && ((self == LIQUID_WATER && other == LIQUID_LAVA) || (other == LIQUID_WATER && self == LIQUID_LAVA))) {
				this->setTile(x, y, z, CLASSIC_0024_TILE_ROCK);
			}
		} else if(tile == CLASSIC_0024_TILE_CALM_WATER || tile == CLASSIC_0024_TILE_CALM_LAVA) {
			//CalmLiquidTile.neighborChanged(): a still liquid with air to the west, east, north, south or below (not above) turns
			//into the moving liquid of its id minus one. Water and lava next to each other make rock first.
			Classic0024Liquid self = liquidOf(tile);
			bool airNear = this->getTile(x - 1, y, z) == 0 || this->getTile(x + 1, y, z) == 0 || this->getTile(x, y, z - 1) == 0 ||
				this->getTile(x, y, z + 1) == 0 || this->getTile(x, y - 1, z) == 0;
			Classic0024Liquid other = liquidOf(changed);
			if(changed != 0 && ((self == LIQUID_WATER && other == LIQUID_LAVA) || (other == LIQUID_WATER && self == LIQUID_LAVA))) {
				this->setTile(x, y, z, CLASSIC_0024_TILE_ROCK);
				return;
			}
			if(airNear) {
				this->setTileNoUpdate(x, y, z, tile - 1);
			}
		}
	}

	//Level.swap(): the blocks of two places change places, and the neighbors of both are told
	void swap(int32_t x1, int32_t y1, int32_t z1, int32_t x2, int32_t y2, int32_t z2) {
		int32_t a = this->getTile(x1, y1, z1);
		int32_t b = this->getTile(x2, y2, z2);
		this->setTileNoNeighborChange(x1, y1, z1, b);
		this->setTileNoNeighborChange(x2, y2, z2, a);
		this->updateNeighborsAt(x1, y1, z1, b);
		this->updateNeighborsAt(x2, y2, z2, a);
	}

	//FallingTile.tryToFall(): the sand or the gravel at (x, y, z) falls through air and liquids until the block below it is solid
	void tryToFall(int32_t x, int32_t y, int32_t z) {
		int32_t cy = y;
		while(true) {
			int32_t below = this->getTile(x, cy - 1, z);
			bool passes;
			if(below == 0) {
				passes = true;
			} else {
				Classic0024Liquid liquid = liquidOf(below);
				passes = liquid == LIQUID_WATER || liquid == LIQUID_LAVA;
			}

			if(!passes || cy <= 0) {
				if(cy != y) {
					int32_t cur = this->getTile(x, cy, z);
					if(cur > 0 && liquidOf(cur) != LIQUID_NONE) {
						this->setTileNoUpdate(x, cy, z, 0);
					}
					this->swap(x, y, z, x, cy, z);
				}
				return;
			}

			--cy;
		}
	}

	//Level.maybeGrowTree(): a tree with its trunk on (x, y - 1, z), if there is room for it and the block below is grass.
	//The trunk is 4 to 6 blocks high, and the leaves are two layers of 5 x 5 with the corners sometimes missing, and two layers
	//of 3 x 3 on the top.
	bool maybeGrowTree(int32_t x, int32_t y, int32_t z) {
		int32_t trunk = this->levelRandom.nextInt(3) + 4;
		bool clear = true;

		for(int32_t v6 = y; v6 <= y + 1 + trunk; ++v6) {
			int32_t v7 = 1;
			if(v6 == y) {
				v7 = 0;
			}

			if(v6 >= y + 1 + trunk - 2) {
				v7 = 2;
			}

			for(int32_t v8 = x - v7; v8 <= x + v7 && clear; ++v8) {
				for(int32_t v9 = z - v7; v9 <= z + v7 && clear; ++v9) {
					if(v8 >= 0 && v6 >= 0 && v9 >= 0 && v8 < this->width && v6 < this->depth && v9 < this->height) {
						int32_t v10 = blocks[this->index(v8, v6, v9)];
						if(v10 != 0) {
							clear = false;
						}
					} else {
						clear = false;
					}
				}
			}
		}

		if(!clear) {
			return false;
		}

		//(var2 - 1) is read without a bounds check in the original: y is at least 2 here, because the heights are at least 1
		int32_t below = blocks[this->index(x, y - 1, z)];
		if(below == CLASSIC_0024_TILE_GRASS && y < this->depth - trunk - 1) {
			this->setTile(x, y - 1, z, CLASSIC_0024_TILE_DIRT);

			for(int32_t v13 = y - 3 + trunk; v13 <= y + trunk; ++v13) {
				int32_t v8 = v13 - (y + trunk);
				int32_t v9 = 1 - v8 / 2;

				for(int32_t v10 = x - v9; v10 <= x + v9; ++v10) {
					int32_t dx = v10 - x;

					for(int32_t v6 = z - v9; v6 <= z + v9; ++v6) {
						int32_t dz = v6 - z;
						//The corners of the layer are kept at random, but not on the top layer (v8 == 0). The random number is only
						//taken for a corner, as the original does with its || and && operators.
						bool leaf;
						if(iabs(dx) != v9 || iabs(dz) != v9) {
							leaf = true;
						} else {
							leaf = this->levelRandom.nextInt(2) != 0 && v8 != 0;
						}

						if(leaf) {
							this->setTile(v10, v13, v6, CLASSIC_0024_TILE_LEAF);
						}
					}
				}
			}

			for(int32_t v13 = 0; v13 < trunk; ++v13) {
				this->setTile(x, y + v13, z, CLASSIC_0024_TILE_LOG);
			}

			return true;
		}

		return false;
	}

	//generateLevel() steps that come before the trees, the same in the original
	void raise(const float v6 = 1.3F) {
		Distort var8(this->random, 8);
		Distort var9(this->random, 8);
		PerlinNoise var10(this->random, 6);

		for(int32_t x = 0; x < this->width; ++x) {
			for(int32_t z = 0; z < this->height; ++z) {
				double var16 = var8.getValue((double)((float)x * v6), (double)((float)z * v6)) / 6.0 + (-4.0);
				double var18 = var9.getValue((double)((float)x * v6), (double)((float)z * v6)) / 5.0 + 10.0 + (-4.0);
				double var20 = var10.getValue((double)x, (double)z) / 8.0;
				if(var20 > 0.0) {
					var18 = var16;
				}

				double var22 = javaMax(var16, var18) / 2.0;
				if(var22 < 0.0) {
					var22 *= 0.8;
				}

				this->heights[(size_t)(x + z * this->width)] = javaInt(var22);
			}
		}
	}

	void erode() {
		Distort var9(this->random, 8);
		Distort var41(this->random, 8);

		for(int32_t x = 0; x < this->width; ++x) {
			for(int32_t z = 0; z < this->height; ++z) {
				double var13 = var9.getValue((double)(x << 1), (double)(z << 1)) / 8.0;
				int32_t var15 = var41.getValue((double)(x << 1), (double)(z << 1)) > 0.0 ? 1 : 0;
				if(var13 > 2.0) {
					int32_t var47 = this->heights[(size_t)(x + z * this->width)];
					//((var47 - var15) / 2 << 1) + var15 of the original: the shift is a multiplication by 2 here
					var47 = (((var47 - var15) / 2) * 2) + var15;
					this->heights[(size_t)(x + z * this->width)] = var47;
				}
			}
		}
	}

	void soil() {
		PerlinNoise var34(this->random, 8);

		for(int32_t x = 0; x < this->width; ++x) {
			for(int32_t z = 0; z < this->height; ++z) {
				int32_t var15 = javaInt(var34.getValue((double)x, (double)z) / 24.0) - 4;
				int32_t var47 = this->heights[(size_t)(x + z * this->width)] + this->waterLevel;
				int32_t var17 = var47 + var15;
				this->heights[(size_t)(x + z * this->width)] = (var47 > var17 ? var47 : var17);
				if(this->heights[(size_t)(x + z * this->width)] > this->depth - 2) {
					this->heights[(size_t)(x + z * this->width)] = this->depth - 2;
				}

				if(this->heights[(size_t)(x + z * this->width)] < 1) {
					this->heights[(size_t)(x + z * this->width)] = 1;
				}

				for(int32_t y = 0; y < this->depth; ++y) {
					int32_t var19 = (y * this->height + z) * this->width + x;
					int32_t var54 = 0;
					if(y <= var47) {
						var54 = CLASSIC_0024_TILE_DIRT;
					}

					if(y <= var17) {
						var54 = CLASSIC_0024_TILE_ROCK;
					}

					if(y == 0) {
						var54 = CLASSIC_0024_TILE_LAVA;
					}

					this->blocks[var19] = (uint8_t)var54;
				}
			}
		}
	}

	void carve() {
		//((w * h * d) / 256 / 64) << 1 of the original
		int32_t count = this->width * this->height * this->depth / 256 / 64 * 2;

		for(int32_t i = 0; i < count; ++i) {
			float var48 = this->random.nextFloat() * (float)this->width;
			float var49 = this->random.nextFloat() * (float)this->depth;
			float var50 = this->random.nextFloat() * (float)this->height;
			float r1 = this->random.nextFloat();
			float r2 = this->random.nextFloat();
			int32_t var52 = javaInt((double)((r1 + r2) * 200.0F));
			float var53 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
			float var55 = 0.0F;
			float var21 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
			float var56 = 0.0F;
			float r3 = this->random.nextFloat();
			float r4 = this->random.nextFloat();
			float var23 = r3 * r4;

			for(int32_t var7 = 0; var7 < var52; ++var7) {
				var48 = (float)((double)var48 + sin((double)var53) * cos((double)var21));
				var50 = (float)((double)var50 + cos((double)var53) * cos((double)var21));
				var49 = (float)((double)var49 + sin((double)var21));
				var53 += var55 * 0.2F;
				var55 *= 0.9F;
				float s1 = this->random.nextFloat();
				float s2 = this->random.nextFloat();
				var55 += s1 - s2;
				var21 += var56 * 0.5F;
				var21 *= 0.5F;
				var56 *= 12.0F / 16.0F;
				float s3 = this->random.nextFloat();
				float s4 = this->random.nextFloat();
				var56 += s3 - s4;
				if(this->random.nextFloat() >= 0.25F) {
					float a1 = this->random.nextFloat();
					float var37 = var48 + (a1 * 4.0F - 2.0F) * 0.2F;
					float a2 = this->random.nextFloat();
					float var42 = var49 + (a2 * 4.0F - 2.0F) * 0.2F;
					float a3 = this->random.nextFloat();
					float var12 = var50 + (a3 * 4.0F - 2.0F) * 0.2F;
					float var24 = ((float)this->depth - var42) / (float)this->depth;
					var24 = 1.2F + (var24 * 3.5F + 1.0F) * var23;
					var24 = (float)(sin((double)var7 * JAVA_PI / (double)var52) * (double)var24);

					int32_t maxX = javaInt((double)(var37 + var24));
					for(int32_t var25 = javaInt((double)(var37 - var24)); var25 <= maxX; ++var25) {
						int32_t maxY = javaInt((double)(var42 + var24));
						for(int32_t var26 = javaInt((double)(var42 - var24)); var26 <= maxY; ++var26) {
							int32_t maxZ = javaInt((double)(var12 + var24));
							for(int32_t var27 = javaInt((double)(var12 - var24)); var27 <= maxZ; ++var27) {
								float var28 = (float)var25 - var37;
								float var29 = (float)var26 - var42;
								float var30 = (float)var27 - var12;
								var28 = var28 * var28 + var29 * var29 * 2.0F + var30 * var30;
								if(var28 < var24 * var24 && var25 >= 1 && var26 >= 1 && var27 >= 1 && var25 < this->width - 1 &&
									var26 < this->depth - 1 && var27 < this->height - 1) {
									int32_t var57 = (var26 * this->height + var27) * this->width + var25;
									if(this->blocks[var57] == CLASSIC_0024_TILE_ROCK) {
										this->blocks[var57] = 0;
									}
								}
							}
						}
					}
				}
			}
		}
	}

	//addOre() of LevelGen.java: a worm of ore that turns the rock it passes through into ore. "chance" is the percentage of the
	//level that is tried, and the thickness of the worm.
	void addOre(uint8_t ore, int32_t chance) {
		int32_t count = this->width * this->height * this->depth / 256 / 64 * chance / 100;

		for(int32_t i = 0; i < count; ++i) {
			float var9 = this->random.nextFloat() * (float)this->width;
			float var10 = this->random.nextFloat() * (float)this->depth;
			float var11 = this->random.nextFloat() * (float)this->height;
			float r1 = this->random.nextFloat();
			float r2 = this->random.nextFloat();
			int32_t var12 = javaInt((double)((r1 + r2) * 75.0F * (float)chance / 100.0F));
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
				float s1 = this->random.nextFloat();
				float s2 = this->random.nextFloat();
				var14 += s1 - s2;
				var15 += var16 * 0.5F;
				var15 *= 0.5F;
				var16 *= 0.9F;
				float s3 = this->random.nextFloat();
				float s4 = this->random.nextFloat();
				var16 += s3 - s4;
				float var18 = (float)(sin((double)var17 * JAVA_PI / (double)var12) * (double)chance / 100.0 + 1.0);

				int32_t maxX = javaInt((double)(var9 + var18));
				for(int32_t var19 = javaInt((double)(var9 - var18)); var19 <= maxX; ++var19) {
					int32_t maxY = javaInt((double)(var10 + var18));
					for(int32_t var20 = javaInt((double)(var10 - var18)); var20 <= maxY; ++var20) {
						int32_t maxZ = javaInt((double)(var11 + var18));
						for(int32_t var21 = javaInt((double)(var11 - var18)); var21 <= maxZ; ++var21) {
							float var22 = (float)var19 - var9;
							float var23 = (float)var20 - var10;
							float var24 = (float)var21 - var11;
							var22 = var22 * var22 + var23 * var23 * 2.0F + var24 * var24;
							if(var22 < var18 * var18 && var19 >= 1 && var20 >= 1 && var21 >= 1 && var19 < this->width - 1 &&
								var20 < this->depth - 1 && var21 < this->height - 1) {
								int32_t var26 = (var20 * this->height + var21) * this->width + var19;
								if(this->blocks[var26] == CLASSIC_0024_TILE_ROCK) {
									this->blocks[var26] = ore;
								}
							}
						}
					}
				}
			}
		}
	}

	//floodFillLiquid(x, y, z, source, tt) of LevelGen.java, line by line, with the source being air (the original tests every block
	//against 0). It fills with "target" the air that can be reached from (x, y, z): the run of the same row (x), the blocks next to it
	//on z and the blocks below it. Lava that floods water turns that water into rock.
	void floodFillLiquid(int32_t x, int32_t y, int32_t z, uint8_t target) {
		std::vector<std::vector<int32_t> > saved;	//var21: the full arrays of coords that were put aside by this call
		int32_t hMask = this->height - 1;			//var9
		int32_t wMask = this->width - 1;			//var10
		int32_t upStep = this->width * this->height;	//var1: the distance between two layers

		//this.coords[0] = ((y << hBits) + z << wBits) + x, and the stack has one entry
		int32_t top = 1;		//var22
		this->coords[0] = (((y << this->hBits) + z) << this->wBits) + x;

		//this.coords[var22++] = value: after putting aside the full array (var22 == this.coords.length), a new one is made
		auto push = [&](int32_t value) {
			if(top == (int32_t)COORDS_LENGTH) {
				saved.push_back(std::vector<int32_t>());
				saved.back().swap(this->coords);
				this->coords.assign((size_t)COORDS_LENGTH, 0);
				top = 0;
			}
			this->coords[(size_t)top++] = value;
		};

		while(top > 0) {
			--top;
			int32_t cl = this->coords[(size_t)top];	//var2
			if(top == 0 && !saved.empty()) {
				//IT HAPPENED!: the stack is empty, so the array that was put aside is taken back
				this->coords.swap(saved.back());
				saved.pop_back();
				top = COORDS_LENGTH;
			}

			int32_t z0 = (cl >> this->wBits) & hMask;			//var3
			int32_t y0 = cl >> (this->wBits + this->hBits);		//var11
			int32_t x0 = cl & wMask;									//var12

			//The run of air that contains cl: it starts at x0 and ends at x1 (excluded)
			int32_t x1 = x0;										//var15
			for(; x0 > 0 && blocks[cl - 1] == 0; --cl) {
				--x0;
			}
			while(x1 < this->width && blocks[cl + x1 - x0] == 0) {
				++x1;
			}

			bool lastNorth = false;	//var23
			bool lastSouth = false;	//var24
			bool lastBelow = false;	//var18

			for(int32_t xx = x0; xx < x1; ++xx) {
				blocks[cl] = target;

				if(z0 > 0) {
					bool airNorth = blocks[cl - this->width] == 0;
					if(airNorth && !lastNorth) {
						push(cl - this->width);
					}
					lastNorth = airNorth;
				}

				if(z0 < this->height - 1) {
					bool airSouth = blocks[cl + this->width] == 0;
					if(airSouth && !lastSouth) {
						push(cl + this->width);
					}
					lastSouth = airSouth;
				}

				if(y0 > 0) {
					uint8_t below = blocks[cl - upStep];	//var25
					if((target == CLASSIC_0024_TILE_LAVA || target == CLASSIC_0024_TILE_CALM_LAVA) &&
						(below == CLASSIC_0024_TILE_WATER || below == CLASSIC_0024_TILE_CALM_WATER)) {
						blocks[cl - upStep] = CLASSIC_0024_TILE_ROCK;
					}

					bool airBelow = below == 0;
					if(airBelow && !lastBelow) {
						push(cl - upStep);
					}
					lastBelow = airBelow;
				}

				++cl;
			}
		}
	}

	//water() of generateLevel(): the sea is the air of the level that is reachable from the edges (and from some random points)
	//at the sea level, y = 31
	void water() {
		for(int32_t x = 0; x < this->width; ++x) {
			this->floodFillLiquid(x, this->depth / 2 - 1, 0, CLASSIC_0024_TILE_CALM_WATER);
			this->floodFillLiquid(x, this->depth / 2 - 1, this->height - 1, CLASSIC_0024_TILE_CALM_WATER);
		}

		for(int32_t z = 0; z < this->height; ++z) {
			this->floodFillLiquid(0, this->depth / 2 - 1, z, CLASSIC_0024_TILE_CALM_WATER);
			this->floodFillLiquid(this->width - 1, this->depth / 2 - 1, z, CLASSIC_0024_TILE_CALM_WATER);
		}

		int32_t count = this->width * this->height / 8000;
		for(int32_t i = 0; i < count; ++i) {
			int32_t x = this->random.nextInt(this->width);
			int32_t y = this->waterLevel - 1 - this->random.nextInt(2);
			int32_t z = this->random.nextInt(this->height);
			if(blocks[this->index(x, y, z)] == 0) {
				this->floodFillLiquid(x, y, z, CLASSIC_0024_TILE_CALM_WATER);
			}
		}
	}

	//addLava() of LevelGen.java: still lava that floods from random points of the lower half of the level
	void addLava() {
		int32_t count = this->width * this->height * this->depth / 20000;

		for(int32_t i = 0; i < count; ++i) {
			int32_t x = this->random.nextInt(this->width);
			float r1 = this->random.nextFloat();
			float r2 = this->random.nextFloat();
			int32_t y = (int32_t)(r1 * r2 * (float)(this->waterLevel - 3));
			int32_t z = this->random.nextInt(this->height);
			if(blocks[this->index(x, y, z)] == 0) {
				this->floodFillLiquid(x, y, z, CLASSIC_0024_TILE_CALM_LAVA);
			}
		}
	}

	//addBeaches() of LevelGen.java: sand and gravel near the sea level, and grass on the rest of the top blocks
	void addBeaches() {
		PerlinNoise var5(this->random, 8);
		PerlinNoise var6(this->random, 8);

		for(int32_t x = 0; x < this->width; ++x) {
			for(int32_t z = 0; z < this->height; ++z) {
				bool var9 = var5.getValue((double)x, (double)z) > 8.0;
				bool var10 = var6.getValue((double)x, (double)z) > 12.0;
				int32_t var11 = this->heights[(size_t)(x + z * this->width)];
				int32_t var12 = (var11 * this->height + z) * this->width + x;
				int32_t var13 = blocks[((var11 + 1) * this->height + z) * this->width + x];
				if((var13 == CLASSIC_0024_TILE_WATER || var13 == CLASSIC_0024_TILE_CALM_WATER) && var11 <= this->depth / 2 - 1 && var10) {
					this->blocks[var12] = CLASSIC_0024_TILE_GRAVEL;
				}

				if(var13 == 0) {
					int32_t var14 = CLASSIC_0024_TILE_GRASS;
					if(var11 <= this->depth / 2 - 1 && var9) {
						var14 = CLASSIC_0024_TILE_SAND;
					}

					this->blocks[var12] = (uint8_t)var14;
				}
			}
		}
	}

	//plantTrees() of LevelGen.java: flowers and roses on the grass. They are written straight into the blocks, as the original does.
	void plantTrees() {
		int32_t count = this->width * this->height / 3000;

		for(int32_t i = 0; i < count; ++i) {
			int32_t var5 = this->random.nextInt(2);
			int32_t var6 = this->random.nextInt(this->width);
			int32_t var7 = this->random.nextInt(this->height);

			for(int32_t var8 = 0; var8 < 10; ++var8) {
				int32_t var9 = var6;
				int32_t var10 = var7;

				for(int32_t var11 = 0; var11 < 5; ++var11) {
					int32_t a1 = this->random.nextInt(6);
					int32_t a2 = this->random.nextInt(6);
					var9 += a1 - a2;
					int32_t a3 = this->random.nextInt(6);
					int32_t a4 = this->random.nextInt(6);
					var10 += a3 - a4;
					//(var5 < 2 || random.nextInt(4) == 0): var5 is 0 or 1, so the random number is never taken
					if((var5 < 2 || this->random.nextInt(4) == 0) && var9 >= 0 && var10 >= 0 && var9 < this->width && var10 < this->height) {
						int32_t var12 = this->heights[(size_t)(var9 + var10 * this->width)] + 1;
						bool var13 = (blocks[this->index(var9, var12, var10)] & 255) == 0;
						if(var13) {
							int32_t var14 = this->index(var9, var12, var10);
							var12 = blocks[this->index(var9, var12 - 1, var10)] & 255;
							if(var12 == CLASSIC_0024_TILE_GRASS) {
								if(var5 == 0) {
									this->blocks[var14] = CLASSIC_0024_TILE_FLOWER;
								} else if(var5 == 1) {
									this->blocks[var14] = CLASSIC_0024_TILE_ROSE;
								}
							}
						}
					}
				}
			}
		}
	}

	//addMushrooms() of LevelGen.java: mushrooms on the rock of the caves. They are written straight into the blocks.
	void addMushrooms() {
		int32_t mushrooms = 0;
		int32_t count = this->width * this->height * this->depth / 2000;

		for(int32_t i = 0; i < count; ++i) {
			int32_t var6 = this->random.nextInt(2);
			int32_t var7 = this->random.nextInt(this->width);
			int32_t var8 = this->random.nextInt(this->depth);
			int32_t var9 = this->random.nextInt(this->height);

			for(int32_t var10 = 0; var10 < 20; ++var10) {
				int32_t var11 = var7;
				int32_t var12 = var8;
				int32_t var13 = var9;

				for(int32_t var14 = 0; var14 < 5; ++var14) {
					int32_t a1 = this->random.nextInt(6);
					int32_t a2 = this->random.nextInt(6);
					var11 += a1 - a2;
					int32_t a3 = this->random.nextInt(2);
					int32_t a4 = this->random.nextInt(2);
					var12 += a3 - a4;
					int32_t a5 = this->random.nextInt(6);
					int32_t a6 = this->random.nextInt(6);
					var13 += a5 - a6;
					if((var6 < 2 || this->random.nextInt(4) == 0) && var11 >= 0 && var13 >= 0 && var12 >= 1 && var11 < this->width &&
						var13 < this->height && var12 < this->heights[(size_t)(var11 + var13 * this->width)] - 1) {
						bool var15 = (blocks[this->index(var11, var12, var13)] & 255) == 0;
						if(var15) {
							int32_t var17 = this->index(var11, var12, var13);
							int32_t var16 = blocks[this->index(var11, var12 - 1, var13)] & 255;
							if(var16 == CLASSIC_0024_TILE_ROCK) {
								if(var6 == 0) {
									this->blocks[var17] = CLASSIC_0024_TILE_MUSHROOM1;
								} else if(var6 == 1) {
									this->blocks[var17] = CLASSIC_0024_TILE_MUSHROOM2;
								}

								++mushrooms;
							}
						}
					}
				}
			}
		}
	}

	//generateTrees() of LevelGen.java: it picks places and tries Level.maybeGrowTree() at them
	void generateTrees() {
		int32_t count = this->width * this->height / 4000;

		for(int32_t i = 0; i < count; ++i) {
			int32_t var6 = this->random.nextInt(this->width);
			int32_t var7 = this->random.nextInt(this->height);

			for(int32_t var8 = 0; var8 < 20; ++var8) {
				int32_t var9 = var6;
				int32_t var10 = var7;

				for(int32_t var11 = 0; var11 < 20; ++var11) {
					int32_t a1 = this->random.nextInt(6);
					int32_t a2 = this->random.nextInt(6);
					var9 += a1 - a2;
					int32_t a3 = this->random.nextInt(6);
					int32_t a4 = this->random.nextInt(6);
					var10 += a3 - a4;
					if(var9 >= 0 && var10 >= 0 && var9 < this->width && var10 < this->height) {
						int32_t var12 = this->heights[(size_t)(var9 + var10 * this->width)] + 1;
						if(this->random.nextInt(4) == 0) {
							this->maybeGrowTree(var9, var12, var10);
						}
					}
				}
			}
		}
	}
};

}	//namespace

//generateLevel(name, width, height, depth) of LevelGen.java of Minecraft Classic 0.24 Survival Test, line by line. The original does
//its steps in this order, all of them with one Random, and then the trees with the Random of the level.
void Classic0024LevelGen::generateLevel(int32_t width, int32_t height, int32_t seed, uint8_t* blocks) {
	Classic0024Gen gen(width, height, blocks, noiseSeed(seed, 0), noiseSeed(seed, 1));

	gen.raise();
	gen.erode();
	gen.soil();
	gen.carve();
	gen.addOre(CLASSIC_0024_TILE_COAL_ORE, 90);
	gen.addOre(CLASSIC_0024_TILE_IRON_ORE, 70);
	gen.addOre(CLASSIC_0024_TILE_GOLD_ORE, 50);
	gen.water();
	gen.addLava();
	gen.addBeaches();
	gen.plantTrees();
	gen.addMushrooms();
	//Level.setData() -> initTransient() of the original makes the Random of the level, and its first number is the randValue
	//of the level. The trees take their numbers after it.
	gen.levelRandom.nextInt();
	gen.generateTrees();
}
