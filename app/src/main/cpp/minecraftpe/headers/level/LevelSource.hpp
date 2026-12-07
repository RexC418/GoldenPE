#pragma once
#include <_types.h>

struct Material;
struct Biome;

struct LevelSource{
	virtual ~LevelSource(){}
	virtual int32_t getTile(int32_t, int32_t, int32_t) = 0;
	virtual bool_t isEmptyTile(int32_t, int32_t, int32_t) = 0;
	virtual float getBrightness(int32_t, int32_t, int32_t) = 0;
	virtual int32_t getData(int32_t, int32_t, int32_t) = 0;
	virtual Material* getMaterial(int32_t, int32_t, int32_t) = 0;
	virtual bool_t isSolidRenderTile(int32_t, int32_t, int32_t) = 0;
	virtual bool_t isSolidBlockingTile(int32_t, int32_t, int32_t) = 0;
	virtual Biome* getBiome(int32_t, int32_t) = 0;
	//true if outside of the world there is the void instead of the Invisible Bedrock walls
	virtual bool_t hasVoidBorder() {
		return 0;
	}
	//true for the worlds of Classic 0.0.12a and later, which draw their ground, their rock walls and their ocean outside of the world
	virtual bool_t hasClassicSurroundings() {
		return 0;
	}
	//true if (x, y, z) is outside of the walls of the world: 256 x 256 blocks from y = 0 to y = 255 unless the world has its own size
	virtual bool_t isOutsideWorld(int32_t x, int32_t y, int32_t z) {
		return (y | x | (uint32_t)z) > 0xff;
	}
};
