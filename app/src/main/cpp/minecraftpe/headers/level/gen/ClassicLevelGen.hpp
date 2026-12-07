#pragma once
#include <_types.h>
#include <stdint.h>

//Block ids of the Level of Minecraft Classic 0.0.3a (level/tile/Tile.java). 0 is air.
//The generator works with these ids, and Classic003ALevelSource changes them to the blocks of MCPE.
enum ClassicTileId {
	CLASSIC_TILE_AIR = 0,
	CLASSIC_TILE_ROCK = 1,	//Tile.rock  (id 1)
	CLASSIC_TILE_GRASS = 2,	//Tile.grass (id 2)
	CLASSIC_TILE_DIRT = 3	//Tile.dirt  (id 3)
};

//1:1 port of the terrain generator of Minecraft Classic 0.0.3a: LevelGen.generateMap() (level/LevelGen.java), with the
//NoiseMap of level/NoiseMap.java. Classic 0.0.3a creates its level with new Level(256, 256, 64) (Minecraft.java).
//
//The whole level is generated at once, in this order:
//	1. Four noise maps (NoiseMap(0), NoiseMap(0), NoiseMap(1), NoiseMap(1)) decide, for every column, the height of the
//	   grass and dirt and the height of the rock.
//	2. Caves: w * h * d / 256 / 64 random worms that turn the rock they pass through into air.
struct ClassicLevelGen {
	//Fills blocks[(y * height + z) * width + x] with the Classic ids, the layout of Level.java. "blocks" must hold
	//width * height * depth bytes. The same seed always makes the same level (see noiseSeed() in NoiseMap.hpp).
	static void generateMap(int32_t width, int32_t height, int32_t depth, int32_t seed, uint8_t* blocks);
};
