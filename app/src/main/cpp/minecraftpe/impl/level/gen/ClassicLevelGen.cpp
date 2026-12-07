#include <level/gen/ClassicLevelGen.hpp>
#include <level/gen/NoiseMap.hpp>
#include <util/JavaRandom.hpp>
#include <math.h>
#include <string.h>
#include <vector>

#if defined(__clang__)
//Java does not fuse a * b + c into a single rounding, and the cave code below mixes float and double on purpose.
//Keep the compiler from fusing them either, so every operation rounds the same way as in LevelGen.java.
#pragma clang fp contract(off)
#endif

//Math.PI of Java
static const double JAVA_PI = 3.141592653589793;

//The Random of LevelGen (index 4: the four noise maps use indexes 0 to 3)
static const int32_t CAVE_RANDOM_INDEX = 4;

//LevelGen.generateMap() of Minecraft Classic 0.0.3a, line by line.
//The order of the calls to random.nextFloat() is the order of LevelGen.java: the caves depend on it.
void ClassicLevelGen::generateMap(int32_t w, int32_t h, int32_t d, int32_t seed, uint8_t* blocks) {
	//int[] heightmap1 = (new NoiseMap(0)).read(w, h); and the other three
	const size_t mapSize = (size_t)w * (size_t)h;
	std::vector<int32_t> heightmap1(mapSize), heightmap2(mapSize), cf(mapSize), rockMap(mapSize);
	noiseMapRead(noiseSeed(seed, 0), 0, w, h, &heightmap1[0]);
	noiseMapRead(noiseSeed(seed, 1), 0, w, h, &heightmap2[0]);
	noiseMapRead(noiseSeed(seed, 2), 1, w, h, &cf[0]);
	noiseMapRead(noiseSeed(seed, 3), 1, w, h, &rockMap[0]);

	//byte[] blocks = new byte[width * height * depth]: all air
	memset(blocks, CLASSIC_TILE_AIR, (size_t)w * (size_t)h * (size_t)d);

	//The terrain. The Java loops are count (x), i (y) and x (z); every block is written once and nothing is random here, so
	//the heights of a column are computed once, and then the column is filled from the bottom up.
	for(int32_t x = 0; x < w; ++x) {
		for(int32_t z = 0; z < h; ++z) {
			int32_t y = heightmap1[x + z * w];
			int32_t z2 = heightmap2[x + z * w];
			int32_t cfValue = cf[x + z * w];
			if(cfValue < 128) {
				z2 = y;
			}

			int32_t dir1 = y;
			if(z2 > y) {
				dir1 = z2;
			}

			dir1 = dir1 / 8 + d / 3;
			int32_t dira1 = rockMap[x + z * w] / 8 + d / 3;
			if(dira1 > dir1 - 2) {
				dira1 = dir1 - 2;
			}

			for(int32_t i = 0; i < d; ++i) {
				int32_t dira2 = CLASSIC_TILE_AIR;
				if(i == dir1) {
					dira2 = CLASSIC_TILE_GRASS;
				}

				if(i < dir1) {
					dira2 = CLASSIC_TILE_DIRT;
				}

				if(i <= dira1) {
					dira2 = CLASSIC_TILE_ROCK;
				}

				blocks[(i * h + z) * w + x] = (uint8_t)dira2;
			}
		}
	}

	//The caves. "new Random()" of LevelGen, seeded from the seed of the world
	JavaRandom random(noiseSeed(seed, CAVE_RANDOM_INDEX));
	int32_t count = w * h * d / 256 / 64;

	for(int32_t i = 0; i < count; ++i) {
		float var29 = random.nextFloat() * (float)w;
		float var30 = random.nextFloat() * (float)d;
		float var31 = random.nextFloat() * (float)h;
		//(int)(this.random.nextFloat() + this.random.nextFloat() * 150.0F): the left operand is drawn first
		float lengthRandom = random.nextFloat();
		float lengthScale = random.nextFloat();
		int32_t length = (int32_t)(lengthRandom + lengthScale * 150.0f);
		float var32 = (float)((double)random.nextFloat() * JAVA_PI * 2.0);
		float var33 = 0.0f;
		float var34 = (float)((double)random.nextFloat() * JAVA_PI * 2.0);
		float var35 = 0.0f;

		for(int32_t l = 0; l < length; ++l) {
			var29 = (float)((double)var29 + sin((double)var32) * cos((double)var34));
			var31 = (float)((double)var31 + cos((double)var32) * cos((double)var34));
			var30 = (float)((double)var30 + sin((double)var34));
			var32 += var33 * 0.2f;
			var33 *= 0.9f;
			//var33 += this.random.nextFloat() - this.random.nextFloat(): the first call is the left operand
			float first = random.nextFloat();
			float second = random.nextFloat();
			var33 += first - second;
			var34 += var35 * 0.5f;
			var34 *= 0.5f;
			var35 *= 0.9f;
			first = random.nextFloat();
			second = random.nextFloat();
			var35 += first - second;
			float size = (float)(sin((double)l * JAVA_PI / (double)length) * 2.5 + 1.0);

			for(int32_t xx = (int32_t)(var29 - size); xx <= (int32_t)(var29 + size); ++xx) {
				for(int32_t yy = (int32_t)(var30 - size); yy <= (int32_t)(var30 + size); ++yy) {
					for(int32_t zz = (int32_t)(var31 - size); zz <= (int32_t)(var31 + size); ++zz) {
						float xd = (float)xx - var29;
						float yd = (float)yy - var30;
						float zd = (float)zz - var31;
						float dd = xd * xd + yd * yd * 2.0f + zd * zd;
						if(dd < size * size && xx >= 1 && yy >= 1 && zz >= 1 && xx < w - 1 && yy < d - 1 && zz < h - 1) {
							int32_t ii = (yy * h + zz) * w + xx;
							if(blocks[ii] == CLASSIC_TILE_ROCK) {
								blocks[ii] = CLASSIC_TILE_AIR;
							}
						}
					}
				}
			}
		}
	}
}
