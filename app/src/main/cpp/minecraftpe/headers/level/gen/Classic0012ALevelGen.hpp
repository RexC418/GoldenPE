#pragma once
#include <_types.h>
#include <stdint.h>

//Block ids of the Level of Minecraft Classic 0.0.12a (level/tile/Tile.java). 0 is air.
//The generator works with these ids, and Classic0012ALevelSource changes them to the blocks of MCPE.
enum Classic0012ATileId {
	CLASSIC_0012A_TILE_AIR = 0,
	CLASSIC_0012A_TILE_ROCK = 1,		//Tile.rock      (id 1)
	CLASSIC_0012A_TILE_GRASS = 2,		//Tile.grass     (id 2)
	CLASSIC_0012A_TILE_DIRT = 3,		//Tile.dirt      (id 3)
	CLASSIC_0012A_TILE_CALM_WATER = 9,	//Tile.calmWater (id 9)
	CLASSIC_0012A_TILE_CALM_LAVA = 11	//Tile.calmLava  (id 11)
};

//1:1 port of the terrain generator of Minecraft Classic 0.0.12a: Level.generateLevel() (level/Level.java) and the NoiseMap
//of level/NoiseMap.java of that version. It is not the one of Classic 0.0.3a (Classic003ALevelSource), which is older.
//
//Classic 0.0.12a makes its level with new Level(256, 256, 64) and generates all of it at once, in this order:
//	1. Five noise maps decide the height of the dirt, the grass and the rock of every column.
//	2. Caves: 256 random worms that turn the rock they pass through into air.
//	3. Water: the air of the sea level (y = 31) that is reachable from the four edges of the level is filled with still water.
//	4. Lava: 400 random points below the sea level that are air are filled with still lava, with the air they reach.
//
//The original uses new Random() in two places, and it is unseeded. Here both are java.util.Random objects seeded from the
//seed of the world (see noiseSeed() in NoiseMap.hpp), so the same seed makes the same level.
struct Classic0012ALevelGen {
	//Fills blocks[(y * height + z) * width + x] with the Classic ids, the layout of Level.java. "blocks" must hold
	//width * height * depth bytes. The packed coordinates of the flood fill need width == height == 256, as in the original.
	static void generateLevel(int32_t width, int32_t height, int32_t depth, int32_t seed, uint8_t* blocks);
};
