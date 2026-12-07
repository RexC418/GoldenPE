#include <level/gen/Classic0012ALevelGen.hpp>
#include <level/gen/NoiseMap.hpp>
#include <util/JavaRandom.hpp>
#include <math.h>
#include <vector>

#if defined(__clang__)
//Java does not fuse a * b + c into a single rounding, and the cave code below mixes float and double on purpose.
//Keep the compiler from fusing them either, so every operation rounds the same way as in Level.java.
#pragma clang fp contract(off)
#elif defined(__GNUC__)
#pragma GCC optimize("fp-contract=off")
#endif

//Math.PI of Java
static const double JAVA_PI = 3.141592653589793;

//NoiseMap.read(width, height) of Minecraft Classic 0.0.12a (level/NoiseMap.java), line by line.
//
//"random" is the Random that the generator shares with its five noise maps and its caves (LevelGen.random), so the maps
//must be read in the same order as in Level.generateLevel(). "flag" is the flag of the NoiseMap: when it is set, the first
//value of every point that is not on the first row or column is drawn again from another range, and the points of the first
//row and column become 0. Those two draws are the reason why the flag changes the sequence of random numbers.
static void noiseMapRead(JavaRandom& random, int32_t levels, bool_t flag, int32_t width, int32_t height, int32_t* out) {
	const int32_t fuzz = 16;
	std::vector<int32_t> tmp((size_t)width * (size_t)height);

	int32_t x;
	int32_t y;
	int32_t size = width >> levels;
	for(y = 0; y < height; y += size) {
		for(x = 0; x < width; x += size) {
			tmp[x + y * width] = (random.nextInt(256) - 128) * fuzz;
			if(flag) {
				if(x != 0 && y != 0) {
					tmp[x + y * width] = (random.nextInt(192) - 64) * fuzz;
				} else {
					tmp[x + y * width] = 0;
				}
			}
		}
	}

	for(size = width >> levels; size > 1; size /= 2) {
		int32_t amplitude = 256 * (size << levels);
		int32_t half = size / 2;

		//Centers of the squares
		for(y = 0; y < height; y += size) {
			for(x = 0; x < width; x += size) {
				int32_t c = tmp[x % width + y % height * width];
				int32_t r = tmp[(x + size) % width + y % height * width];
				int32_t d = tmp[x % width + (y + size) % height * width];
				int32_t mu = tmp[(x + size) % width + (y + size) % height * width];
				tmp[x + half + (y + half) * width] = (c + d + r + mu) / 4 + random.nextInt(amplitude << 1) - amplitude;
				if(flag && (x == 0 || y == 0)) {
					tmp[x + y * width] = 0;
				}
			}
		}

		//Midpoints of the edges
		for(y = 0; y < height; y += size) {
			for(x = 0; x < width; x += size) {
				int32_t c = tmp[x + y * width];
				int32_t r = tmp[(x + size) % width + y * width];
				int32_t d = tmp[x + (y + size) % width * width];
				int32_t mu = tmp[((x + half) & (width - 1)) + ((y + half - size) & (height - 1)) * width];
				int32_t ml = tmp[((x + half - size) & (width - 1)) + ((y + half) & (height - 1)) * width];
				int32_t m = tmp[(x + half) % width + (y + half) % height * width];
				int32_t u = (c + r + m + mu) / 4 + random.nextInt(amplitude << 1) - amplitude;
				int32_t l = (c + d + m + ml) / 4 + random.nextInt(amplitude << 1) - amplitude;
				tmp[x + half + y * width] = u;
				tmp[x + (y + half) * width] = l;
			}
		}
	}

	for(y = 0; y < height; ++y) {
		for(x = 0; x < width; ++x) {
			out[x + y * width] = tmp[x % width + y % height * width] / 512 + 128;
		}
	}
}

//Level.floodFill(x, y, z, 0, tile) of Minecraft Classic 0.0.12a, line by line.
//
//It fills with "tile" the air that can be reached from (x, y, z): the air of the same row (x), the air next to it on the z axis
//and the air below it. The coordinates to visit are kept in a stack made of arrays of 1048576 entries, like the original does:
//when the current array is full it is put aside, and it is taken back when the stack gets to its last entry. The packing
//(y << 16 | z << 8 | x) needs a level of 256 x 256 blocks.
struct Classic0012AFlood {
	enum {
		COORDS_LENGTH = 1048576
	};

	int32_t width;
	int32_t height;
	uint8_t* blocks;
	std::vector<int32_t> coords; //this.coords of Level

	Classic0012AFlood(int32_t width, int32_t height, uint8_t* blocks) : width(width), height(height), blocks(blocks), coords(COORDS_LENGTH) {
	}

	void run(int32_t x, int32_t y, int32_t z, uint8_t tile);
};

void Classic0012AFlood::run(int32_t x, int32_t y, int32_t z, uint8_t tile) {
	std::vector<std::vector<int32_t> > left; //var19: the full arrays that were put aside by this call
	int32_t top = 1; //var20: how many entries of "coords" are in the stack
	const int32_t mask = 255; //var7 and var8: height - 1 and width - 1 of the 256 x 256 level
	const int32_t stride = this->width * this->height; //var1 after the assignment in floodFill: the distance to the row below

	this->coords[0] = (((y << 8) + z) << 8) + x;

	//Pushes a coordinate on the stack. When the current array is full, it is put aside and a new one is used.
	//Same as the push of Level.floodFill: "top" and "left" are its var20 and var19, and "this->coords" is this.coords.
	auto push = [&](int32_t value) {
		if(top == (int32_t)this->coords.size()) {
			left.push_back(std::vector<int32_t>());
			left.back().swap(this->coords);
			this->coords.assign(COORDS_LENGTH, 0);
			top = 0;
		}
		this->coords[top++] = value;
	};

	while(top > 0) {
		--top;
		int32_t p = this->coords[top]; //var2: the packed coordinate of the air being filled
		if(top == 0 && !left.empty()) {
			this->coords.swap(left.back());
			left.pop_back();
			top = (int32_t)this->coords.size();
		}

		int32_t z0 = (p >> 8) & mask; //var3
		int32_t y0 = p >> 16; //var9
		int32_t x0 = p & mask; //var10

		//The run of air of this row that contains the coordinate: [x0, right)
		int32_t right = x0; //var13
		for(; x0 > 0 && this->blocks[p - 1] == 0; --p) {
			--x0;
		}
		while(right < this->width && this->blocks[p + right - x0] == 0) {
			++right;
		}

		bool_t upAir = 0; //var21: the air above the previous block of the run (z - 1)
		bool_t downAir = 0; //var22: the air below the previous block of the run (z + 1)
		bool_t belowAir = 0; //var16: the air under the previous block of the run (y - 1)

		for(; x0 < right; ++x0) {
			this->blocks[p] = tile;
			bool_t air;
			if(z0 > 0) {
				air = this->blocks[p - this->width] == 0;
				if(air && !upAir) {
					push(p - this->width);
				}
				upAir = air;
			}

			if(z0 < this->height - 1) {
				air = this->blocks[p + this->width] == 0;
				if(air && !downAir) {
					push(p + this->width);
				}
				downAir = air;
			}

			if(y0 > 0) {
				air = this->blocks[p - stride] == 0;
				if(air && !belowAir) {
					push(p - stride);
				}
				belowAir = air;
			}

			++p;
		}
	}
}

//Level.generateLevel() of Minecraft Classic 0.0.12a, line by line.
//
//The original visits the blocks as x, y, z and computes each one from the noise maps. Here every column (x, z) is computed
//once and then written from the bottom (y = 0) to the top. The result is the same, because a column only depends on the
//noise maps, never on the other blocks of the level.
void Classic0012ALevelGen::generateLevel(int32_t width, int32_t height, int32_t depth, int32_t seed, uint8_t* blocks) {
	//LevelGen.random, the Random of the noise maps and the caves
	JavaRandom genRandom(noiseSeed(seed, 0));
	//Level.random, the Random of the lava. The constructor of Level draws randValue from it before anything else.
	JavaRandom levelRandom(noiseSeed(seed, 1));
	levelRandom.nextInt();

	//int[] var6 = (new NoiseMap(var1.random, 1, true)).read(var3, var4); and the other four maps, in this order
	const size_t mapSize = (size_t)width * (size_t)height;
	std::vector<int32_t> map6(mapSize), map7(mapSize), map8(mapSize), map9(mapSize), map10(mapSize);
	noiseMapRead(genRandom, 1, 1, width, height, &map6[0]);
	noiseMapRead(genRandom, 0, 1, width, height, &map7[0]);
	noiseMapRead(genRandom, 2, 0, width, height, &map8[0]);
	noiseMapRead(genRandom, 4, 0, width, height, &map9[0]);
	noiseMapRead(genRandom, 1, 1, width, height, &map10[0]);

	//The terrain: one column at a time. The height of the grass and the rock of a column is computed once.
	const int32_t half = depth / 2; //var12
	for(int32_t x = 0; x < width; ++x) {
		for(int32_t z = 0; z < height; ++z) {
			int32_t i = x + z * width;
			int32_t var16 = map6[i];
			int32_t var17 = map7[i];
			int32_t var18 = map8[i];
			int32_t var19 = map9[i];
			if(var18 < 128) {
				var17 = var16;
			}

			int32_t var20 = var16;
			if(var17 > var16) {
				var20 = var17;
			}

			var20 = (var20 - 128) / 8;
			var20 = var20 + half - 1;
			//The rock height is computed before the height of the grass is adjusted below, as in the original
			int32_t var21 = ((map10[i] - 128) / 6 + half + var20) / 2;
			if(var19 < 92) {
				var20 = (var20 / 2) * 2;
			} else if(var19 < 160) {
				var20 = (var20 / 4) * 4;
			}

			if(var20 < half - 2) {
				var20 = (var20 - half) / 2 + half;
			}

			if(var21 > var20 - 2) {
				var21 = var20 - 2;
			}

			for(int32_t y = 0; y < depth; ++y) {
				uint8_t var23 = CLASSIC_0012A_TILE_AIR;
				if(y == var20 && y >= half) {
					var23 = CLASSIC_0012A_TILE_GRASS;
				}

				if(y < var20) {
					var23 = CLASSIC_0012A_TILE_DIRT;
				}

				if(y <= var21) {
					var23 = CLASSIC_0012A_TILE_ROCK;
				}

				blocks[(y * height + z) * width + x] = var23;
			}
		}
	}

	//The caves, with genRandom, the Random of LevelGen, after the noise maps. Every call is in the same order as in the original.
	int32_t caves = width * height * depth / 256 / 64; //var30
	for(int32_t worm = 0; worm < caves; ++worm) {
		float var33 = genRandom.nextFloat() * (float)width;
		float var35 = genRandom.nextFloat() * (float)depth;
		float var37 = genRandom.nextFloat() * (float)height;
		//(int)(this.random.nextFloat() + this.random.nextFloat() * 150.0F): the left operand is drawn first
		float lengthRandom = genRandom.nextFloat();
		float lengthScale = genRandom.nextFloat();
		int32_t var12 = (int32_t)(lengthRandom + lengthScale * 150.0f);
		float var39 = (float)((double)genRandom.nextFloat() * JAVA_PI * 2.0);
		float var40 = 0.0f;
		float var41 = (float)((double)genRandom.nextFloat() * JAVA_PI * 2.0);
		float var42 = 0.0f;

		for(int32_t step = 0; step < var12; ++step) {
			var33 = (float)((double)var33 + sin((double)var39) * cos((double)var41));
			var37 = (float)((double)var37 + cos((double)var39) * cos((double)var41));
			var35 = (float)((double)var35 + sin((double)var41));
			var39 += var40 * 0.2f;
			var40 *= 0.9f;
			//var40 += this.random.nextFloat() - this.random.nextFloat(): the first call is the left operand
			float first = genRandom.nextFloat();
			float second = genRandom.nextFloat();
			var40 += first - second;
			var41 += var42 * 0.5f;
			var41 *= 0.5f;
			var42 *= 0.9f;
			first = genRandom.nextFloat();
			second = genRandom.nextFloat();
			var42 += first - second;

			float var43 = (float)(sin((double)step * JAVA_PI / (double)var12) * 2.5 + 1.0);

			for(int32_t xx = (int32_t)(var33 - var43); xx <= (int32_t)(var33 + var43); ++xx) {
				for(int32_t yy = (int32_t)(var35 - var43); yy <= (int32_t)(var35 + var43); ++yy) {
					for(int32_t zz = (int32_t)(var37 - var43); zz <= (int32_t)(var37 + var43); ++zz) {
						float var44 = (float)xx - var33;
						float var45 = (float)yy - var35;
						float var24 = (float)zz - var37;
						var24 = var44 * var44 + var45 * var45 * 2.0f + var24 * var24;
						if(var24 < var43 * var43 && xx >= 1 && yy >= 1 && zz >= 1 && xx < width - 1 && yy < depth - 1 && zz < height - 1) {
							int32_t index = (yy * height + zz) * width + xx;
							if(blocks[index] == CLASSIC_0012A_TILE_ROCK) {
								blocks[index] = CLASSIC_0012A_TILE_AIR;
							}
						}
					}
				}
			}
		}
	}

	//The water: the air of the sea level (depth / 2 - 1) that is reachable from the four edges of the level
	Classic0012AFlood flood(width, height, blocks);
	const int32_t seaLevel = depth / 2 - 1;
	for(int32_t x = 0; x < width; ++x) {
		flood.run(x, seaLevel, 0, CLASSIC_0012A_TILE_CALM_WATER);
		flood.run(x, seaLevel, height - 1, CLASSIC_0012A_TILE_CALM_WATER);
	}
	for(int32_t z = 0; z < height; ++z) {
		flood.run(0, seaLevel, z, CLASSIC_0012A_TILE_CALM_WATER);
		flood.run(width - 1, seaLevel, z, CLASSIC_0012A_TILE_CALM_WATER);
	}

	//The lava: 400 random points of the lower half of the level. The ones that are air get filled with lava.
	for(int32_t i = 0; i < 400; ++i) {
		int32_t x = levelRandom.nextInt(width);
		int32_t y = levelRandom.nextInt(depth / 2);
		int32_t z = levelRandom.nextInt(height);
		if(blocks[(y * height + z) * width + x] == CLASSIC_0012A_TILE_AIR) {
			flood.run(x, y, z, CLASSIC_0012A_TILE_CALM_LAVA);
		}
	}
}
