#pragma once
#include <_types.h>
#include <stdint.h>

//Block ids of the Level of Minecraft Classic 0.0.13a (level/tile/Tile.java). 0 is air.
//The generator works with these ids, and Classic0013ALevelSource changes them to the blocks of MCPE.
enum Classic0013ATileId {
	CLASSIC_0013A_TILE_AIR = 0,
	CLASSIC_0013A_TILE_ROCK = 1,		//Tile.rock      (id 1)
	CLASSIC_0013A_TILE_GRASS = 2,		//Tile.grass     (id 2)
	CLASSIC_0013A_TILE_DIRT = 3,		//Tile.dirt      (id 3)
	CLASSIC_0013A_TILE_WATER = 8,		//Tile.water     (id 8): the moving water. The generator does not place it, the lava checks for it
	CLASSIC_0013A_TILE_CALM_WATER = 9,	//Tile.calmWater (id 9)
	CLASSIC_0013A_TILE_LAVA = 10,		//Tile.lava      (id 10): the moving lava. The generator does not place it, the water check uses it
	CLASSIC_0013A_TILE_CALM_LAVA = 11	//Tile.calmLava  (id 11)
};

//1:1 port of the terrain generator of Minecraft Classic 0.0.13a: LevelGen.generateLevel() (level/levelgen/LevelGen.java) of that
//version. It is not the one of Classic 0.0.12a (Classic0012ALevelGen), which has noise maps.
//
//Classic 0.0.13a makes its level with Minecraft.java's generateLevel(width, height, depth): (256, 256, 64) by default and
//(32, 512, 64) for the long world. The generator fills all of it, in this order:
//	1. Flat ground: rock up to y = depth / 3, dirt up to y = depth / 2 - 1, and grass at y = depth / 2. Air above it.
//	2. Caves: worms that turn the rock they pass through into air.
//	3. Water: the air of the sea level (y = depth / 2 - 1) that is reachable from the edges of the level is filled with still water.
//	4. Lava: random points of the lower half of the level that are air are filled with still lava, and the water that is under the
//	   lava they reach is turned into rock.
//
//The original uses one new Random() for the caves, the water and the lava, and it is unseeded. Here that Random is a
//java.util.Random seeded from the seed of the world (see noiseSeed() in NoiseMap.hpp), so the same seed makes the same level.
struct Classic0013ALevelGen {
	//Fills blocks[(y * height + z) * width + x] with the Classic ids, the layout of LevelGen.java. The arguments are in the same
	//order as generateLevel(level, user, width, height, depth): "width" is the X size, "height" the Z size and "depth" the Y size.
	//"blocks" must hold width * height * depth bytes.
	static void generateLevel(int32_t width, int32_t height, int32_t depth, int32_t seed, uint8_t* blocks);
};
