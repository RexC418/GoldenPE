#pragma once
#include <_types.h>
#include <stdint.h>

//NoiseMap of Minecraft Classic 0.0.3a (level/NoiseMap.java). It is also the PerlinNoiseFilter of rd-161348.
//
//Fills out[x + y * width] with the values of the map. Every call uses its own java.util.Random, seeded with "seed".
//"levels" is the NoiseMap level: the first random points are spaced width >> levels apart, and the rest of the map is
//made from them with midpoint steps.
void noiseMapRead(int64_t seed, int32_t levels, int32_t width, int32_t height, int32_t* out);

//Seed of the index-th java.util.Random of a world. The Pre-Classic and Classic generators use new Random() in several
//places (every noise map, the caves). Here each one is seeded from the seed of the world, so the same seed makes the same
//world: the chunks that were never saved are generated again every time the world is loaded.
inline int64_t noiseSeed(int32_t worldSeed, int32_t index) {
	return (int64_t)worldSeed ^ ((int64_t)(index + 1) * 0x9E3779B97F4A7C15LL);
}
