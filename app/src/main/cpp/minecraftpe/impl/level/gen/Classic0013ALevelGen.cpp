#include <level/gen/Classic0013ALevelGen.hpp>
#include <level/gen/NoiseMap.hpp>
#include <util/JavaRandom.hpp>
#include <math.h>
#include <vector>

#if defined(__clang__)
//Java does not fuse a * b + c into a single rounding, and the cave code below mixes float and double on purpose.
//Keep the compiler from fusing them either, so every operation rounds the same way as in LevelGen.java.
#pragma clang fp contract(off)
#elif defined(__GNUC__)
#pragma GCC optimize("fp-contract=off")
#endif

//Math.PI of Java
static const double JAVA_PI = 3.141592653589793;

//The fields of LevelGen that the generator uses: its size, its blocks, its Random and its stack of coordinates.
//Every method is the one of LevelGen.java with the same name, line by line.
struct Classic0013AGen {
	enum {
		COORDS_LENGTH = 1048576	//new int[1048576] of LevelGen
	};

	int32_t width;			//X size
	int32_t height;			//Z size
	int32_t depth;			//Y size
	uint8_t* blocks;
	JavaRandom random;		//LevelGen.random: the caves, the water and the lava use it, in that order
	std::vector<int32_t> coords; //LevelGen.coords: the packed coordinates of the flood fill
	int32_t wBits;			//Level.floodFillLiquid: the bits that pack x and z
	int32_t hBits;

	Classic0013AGen(int32_t width, int32_t height, int32_t depth, uint8_t* blocks, int64_t seed)
		: width(width), height(height), depth(depth), blocks(blocks), random(seed), coords(COORDS_LENGTH) {
		//int wBits = 1; for(hBits = 1; 1 << wBits < this.width; ++wBits) { }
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

	void buildBlocks();
	void carveTunnels();
	void addWater();
	void addLava();
	void floodFillLiquid(int32_t x, int32_t y, int32_t z, int32_t source, int32_t tt);
};

//buildBlocks(heightMap) of LevelGen.java. The original visits x, y, z; every block only depends on its own y.
void Classic0013AGen::buildBlocks() {
	int32_t w = this->width;
	int32_t h = this->height;
	int32_t d = this->depth;

	for(int32_t x = 0; x < w; ++x) {
		for(int32_t y = 0; y < d; ++y) {
			for(int32_t z = 0; z < h; ++z) {
				int32_t dh = d / 2;
				int32_t rh = d / 3;
				int32_t i = (y * this->height + z) * this->width + x;
				uint8_t id = CLASSIC_0013A_TILE_AIR;
				if(y == dh && y >= d / 2 - 1) {
					id = CLASSIC_0013A_TILE_GRASS;
				} else if(y <= dh) {
					id = CLASSIC_0013A_TILE_DIRT;
				}

				if(y <= rh) {
					id = CLASSIC_0013A_TILE_ROCK;
				}

				this->blocks[i] = id;
			}
		}
	}
}

//carveTunnels() of LevelGen.java, line by line.
//Java evaluates the operands of + and - from left to right, so every expression that draws two numbers is split in two
//statements: the first draw is the left operand.
void Classic0013AGen::carveTunnels() {
	int32_t w = this->width;
	int32_t h = this->height;
	int32_t d = this->depth;
	int32_t count = w * h * d / 256 / 64;

	for(int32_t i = 0; i < count; ++i) {
		float x = this->random.nextFloat() * (float)w;
		float y = this->random.nextFloat() * (float)d;
		float z = this->random.nextFloat() * (float)h;
		//(int)(this.random.nextFloat() + this.random.nextFloat() * 150.0F)
		float lengthRandom = this->random.nextFloat();
		float lengthScale = this->random.nextFloat();
		int32_t length = (int32_t)(lengthRandom + lengthScale * 150.0F);
		float dir1 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float dira1 = 0.0F;
		float dir2 = (float)((double)this->random.nextFloat() * JAVA_PI * 2.0);
		float dira2 = 0.0F;

		for(int32_t l = 0; l < length; ++l) {
			x = (float)((double)x + sin((double)dir1) * cos((double)dir2));
			z = (float)((double)z + cos((double)dir1) * cos((double)dir2));
			y = (float)((double)y + sin((double)dir2));
			dir1 += dira1 * 0.2F;
			dira1 *= 0.9F;
			//dira1 += this.random.nextFloat() - this.random.nextFloat()
			float first = this->random.nextFloat();
			float second = this->random.nextFloat();
			dira1 += first - second;
			dir2 += dira2 * 0.5F;
			dir2 *= 0.5F;
			dira2 *= 0.9F;
			//dira2 += this.random.nextFloat() - this.random.nextFloat()
			first = this->random.nextFloat();
			second = this->random.nextFloat();
			dira2 += first - second;
			float size = (float)(sin((double)l * JAVA_PI / (double)length) * 2.5 + 1.0);

			for(int32_t xx = (int32_t)(x - size); xx <= (int32_t)(x + size); ++xx) {
				for(int32_t yy = (int32_t)(y - size); yy <= (int32_t)(y + size); ++yy) {
					for(int32_t zz = (int32_t)(z - size); zz <= (int32_t)(z + size); ++zz) {
						float xd = (float)xx - x;
						float yd = (float)yy - y;
						float zd = (float)zz - z;
						float dd = xd * xd + yd * yd * 2.0F + zd * zd;
						if(dd < size * size && xx >= 1 && yy >= 1 && zz >= 1 && xx < this->width - 1 && yy < this->depth - 1 && zz < this->height - 1) {
							int32_t ii = (yy * this->height + zz) * this->width + xx;
							if(this->blocks[ii] == CLASSIC_0013A_TILE_ROCK) {
								this->blocks[ii] = CLASSIC_0013A_TILE_AIR;
							}
						}
					}
				}
			}
		}
	}
}

//addWater() of LevelGen.java, line by line. The random numbers are drawn in the same order: x, then z, for each drop.
void Classic0013AGen::addWater() {
	const uint8_t source = CLASSIC_0013A_TILE_AIR;
	const int32_t target = CLASSIC_0013A_TILE_CALM_WATER;
	const int32_t seaLevel = this->depth / 2 - 1;

	for(int32_t x = 0; x < this->width; ++x) {
		this->floodFillLiquid(x, seaLevel, 0, source, target);
		this->floodFillLiquid(x, seaLevel, this->height - 1, source, target);
	}

	for(int32_t z = 0; z < this->height; ++z) {
		this->floodFillLiquid(0, seaLevel, z, source, target);
		this->floodFillLiquid(this->width - 1, seaLevel, z, source, target);
	}

	for(int32_t i = 0; i < this->width * this->height / 5000; ++i) {
		int32_t x = this->random.nextInt(this->width);
		int32_t y = seaLevel;
		int32_t z = this->random.nextInt(this->height);
		if(this->blocks[(y * this->height + z) * this->width + x] == 0) {
			this->floodFillLiquid(x, y, z, source, target);
		}
	}
}

//addLava() of LevelGen.java, line by line
void Classic0013AGen::addLava() {
	for(int32_t i = 0; i < this->width * this->height * this->depth / 10000; ++i) {
		int32_t x = this->random.nextInt(this->width);
		int32_t y = this->random.nextInt(this->depth / 2);
		int32_t z = this->random.nextInt(this->height);
		if(this->blocks[(y * this->height + z) * this->width + x] == 0) {
			this->floodFillLiquid(x, y, z, 0, CLASSIC_0013A_TILE_CALM_LAVA);
		}
	}
}

//floodFillLiquid(x, y, z, source, tt) of LevelGen.java, line by line.
//
//It fills with "tt" the blocks that are "source" (air) and can be reached from (x, y, z): the run of the same row (x), the
//blocks next to it on z and the blocks below it. The coordinates to visit are kept in a stack made of arrays of 1048576
//entries, like the original does: when the current array is full it is put aside, and it is taken back when the stack gets to
//its last entry. The coordinates are packed with the bits of the width and of the height of the level.
void Classic0013AGen::floodFillLiquid(int32_t x, int32_t y, int32_t z, int32_t source, int32_t tt) {
	uint8_t target = (uint8_t)tt;				//byte target = (byte)tt
	std::vector<std::vector<int32_t> > coordBuffer; //ArrayList coordBuffer: the full arrays that were put aside by this call
	int32_t hMask = this->height - 1;
	int32_t wMask = this->width - 1;
	int32_t upStep = this->width * this->height;

	//this.coords[p] = ((y << hBits) + z << wBits) + x, with p = 0. var29 = p + 1
	int32_t var29 = 1;
	this->coords[0] = (((y << this->hBits) + z) << this->wBits) + x;

	//push: this.coords[var29++] = value, after putting aside the full array (var29 == this.coords.length)
	auto push = [&](int32_t value) {
		if(var29 == (int32_t)this->coords.size()) {
			coordBuffer.push_back(std::vector<int32_t>());
			coordBuffer.back().swap(this->coords);
			this->coords.assign(COORDS_LENGTH, 0);
			var29 = 0;
		}
		this->coords[var29++] = value;
	};

	while(var29 > 0) {
		--var29;
		int32_t cl = this->coords[var29];
		if(var29 == 0 && !coordBuffer.empty()) {
			//IT HAPPENED!: the stack is empty, so the array that was put aside is taken back
			this->coords.swap(coordBuffer.back());
			coordBuffer.pop_back();
			var29 = (int32_t)this->coords.size();
		}

		int32_t z0 = (cl >> this->wBits) & hMask;
		int32_t y0 = cl >> (this->wBits + this->hBits);
		int32_t x0 = cl & wMask;

		int32_t x1;
		for(x1 = x0; x0 > 0 && this->blocks[cl - 1] == source; --cl) {
			--x0;
		}

		while(x1 < this->width && this->blocks[cl + x1 - x0] == source) {
			++x1;
		}

		bool_t lastNorth = 0;
		bool_t lastSouth = 0;
		bool_t lastBelow = 0;

		for(int32_t xx = x0; xx < x1; ++xx) {
			this->blocks[cl] = target;
			bool_t belowId;
			if(z0 > 0) {
				belowId = this->blocks[cl - this->width] == source;
				if(belowId && !lastNorth) {
					push(cl - this->width);
				}

				lastNorth = belowId;
			}

			if(z0 < this->height - 1) {
				belowId = this->blocks[cl + this->width] == source;
				if(belowId && !lastSouth) {
					push(cl + this->width);
				}

				lastSouth = belowId;
			}

			if(y0 > 0) {
				uint8_t var31 = this->blocks[cl - upStep];
				//Lava that floods the water under it turns that water into rock
				if((target == CLASSIC_0013A_TILE_LAVA || target == CLASSIC_0013A_TILE_CALM_LAVA) && (var31 == CLASSIC_0013A_TILE_WATER || var31 == CLASSIC_0013A_TILE_CALM_WATER)) {
					this->blocks[cl - upStep] = CLASSIC_0013A_TILE_ROCK;
				}

				bool_t below = var31 == source;
				if(below && !lastBelow) {
					push(cl - upStep);
				}

				lastBelow = below;
			}

			++cl;
		}
	}
}

//LevelGen.generateLevel(level, userName, width, height, depth) of Minecraft Classic 0.0.13a, line by line.
//The original does its four steps in this order: buildBlocks, carveTunnels, addWater and addLava, all of them with one Random.
void Classic0013ALevelGen::generateLevel(int32_t width, int32_t height, int32_t depth, int32_t seed, uint8_t* blocks) {
	//LevelGen.random: the Random of the caves, the water and the lava, seeded from the seed of the world
	Classic0013AGen gen(width, height, depth, blocks, noiseSeed(seed, 0));
	gen.buildBlocks();
	gen.carveTunnels();
	gen.addWater();
	gen.addLava();
}
