#pragma once
#include <_types.h>
#include <stdint.h>

//Block ids of the Level of Minecraft Classic 0.0.13a_03 (level/tile/Tile.java). 0 is air.
//The generator works with these ids, and Classic0013A03LevelSource changes them to the blocks of MCPE.
enum Classic0013A03TileId {
	CLASSIC_0013A03_TILE_AIR = 0,
	CLASSIC_0013A03_TILE_ROCK = 1,		//Tile.rock       (id 1)
	CLASSIC_0013A03_TILE_GRASS = 2,		//Tile.grass      (id 2)
	CLASSIC_0013A03_TILE_DIRT = 3,		//Tile.dirt       (id 3)
	CLASSIC_0013A03_TILE_WATER = 8,		//Tile.water      (id 8): the moving water. The generator does not place it, the lava checks for it
	CLASSIC_0013A03_TILE_CALM_WATER = 9,	//Tile.calmWater  (id 9)
	CLASSIC_0013A03_TILE_LAVA = 10,		//Tile.lava       (id 10): the moving lava. The generator does not place it, the water check uses it
	CLASSIC_0013A03_TILE_CALM_LAVA = 11	//Tile.calmLava   (id 11)
};

//1:1 port of the terrain generator of Minecraft Classic 0.0.13a_03: LevelGen.generateLevel() (level/levelgen/LevelGen.java)
//of that version, with its noise (level/levelgen/synth/Distort, PerlinNoise and ImprovedNoise). It is not the one of
//Classic 0.0.13a (Classic0013ALevelGen), which has flat ground and no noise.
//
//Classic 0.0.13a_03 makes its level with new Level(256, 256, 64) and ignores the size it is asked for: it always generates
//256 x 256 blocks of ground and 64 high. It generates all of it, in this order:
//	1. Raising: two Distort maps and one PerlinNoise give the height of every column.
//	2. Eroding: two more Distort maps make some of the columns higher or lower.
//	3. Soiling: rock below the height, dirt up to it and grass at the top, at y >= 31.
//	4. Carving: 256 random worms that turn the rock they pass through into air.
//	5. Watering: the air of the sea level (y = 31) that is reachable from the edges of the level, and from 327 random points,
//	   is filled with still water.
//	6. Melting: 419 random points of the lower half of the level that are air are filled with still lava, and the water
//	   under the lava they reach is turned into rock.
//
//The original uses one new Random() for all of it, and it is unseeded. Here that Random is a java.util.Random seeded from
//the seed of the world (see noiseSeed() in NoiseMap.hpp), so the same seed makes the same level.
struct Classic0013A03LevelGen {
	enum {
		WIDTH = 256,	//LevelGen.width:  X size
		LENGTH = 256,	//LevelGen.height: Z size (the height of LevelGen.java)
		DEPTH = 64		//LevelGen.depth:  Y size
	};
	//Fills blocks[(y * LENGTH + z) * WIDTH + x] with the Classic ids, the layout of LevelGen.java. "blocks" must hold
	//WIDTH * LENGTH * DEPTH bytes.
	static void generateLevel(int32_t seed, uint8_t* blocks);
};
