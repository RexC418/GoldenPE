#pragma once
#include <_types.h>
#include <stdint.h>

//Block ids of the Level of Minecraft Classic 0.0.19a (level/tile/Tile.java). 0 is air.
//The generator works with these ids, and Classic0019ALevelSource changes them to the blocks of MCPE.
enum Classic0019ATileId {
	CLASSIC_0019A_TILE_AIR = 0,
	CLASSIC_0019A_TILE_ROCK = 1,			//Tile.rock       (id 1)
	CLASSIC_0019A_TILE_GRASS = 2,			//Tile.grass      (id 2)
	CLASSIC_0019A_TILE_DIRT = 3,			//Tile.dirt       (id 3)
	CLASSIC_0019A_TILE_WATER = 8,			//Tile.water      (id 8): the moving water. The generator does not place it, the lava checks for it
	CLASSIC_0019A_TILE_CALM_WATER = 9,		//Tile.calmWater  (id 9)
	CLASSIC_0019A_TILE_LAVA = 10,			//Tile.lava       (id 10): the moving lava. The generator does not place it, the water check uses it
	CLASSIC_0019A_TILE_CALM_LAVA = 11,		//Tile.calmLava   (id 11)
	CLASSIC_0019A_TILE_SAND = 12,			//Tile.sand       (id 12)
	CLASSIC_0019A_TILE_GRAVEL = 13,			//Tile.gravel     (id 13)
	CLASSIC_0019A_TILE_GOLD_ORE = 14,		//Tile.oreGold    (id 14)
	CLASSIC_0019A_TILE_IRON_ORE = 15,		//Tile.oreIron    (id 15)
	CLASSIC_0019A_TILE_COAL_ORE = 16,		//Tile.oreCoal    (id 16)
	CLASSIC_0019A_TILE_LOG = 17,			//Tile.log        (id 17): the trunk of the trees
	CLASSIC_0019A_TILE_LEAF = 18			//Tile.leaf       (id 18): the leaves of the trees
};

//1:1 port of the terrain generator of Minecraft Classic 0.0.19a: LevelGen.generateLevel() (level/levelgen/LevelGen.java) of
//that version, with its noise (level/levelgen/synth/Distort, PerlinNoise and ImprovedNoise), its caves and its own trees.
//
//Classic 0.0.19a makes its level with Minecraft.java's generateLevel(name, 128 << n, 128 << n, 64), that is 128 x 128,
//256 x 256 or 512 x 512 blocks of ground and 64 high (Small, Normal and Huge). The generator fills all of it, in this order:
//  1. Raising: two Distort maps and one PerlinNoise give the height of every column. A negative height is multiplied by 0.8,
//     so the columns below zero keep 80% of their depth.
//  2. Eroding: two more Distort maps make some of the columns higher or lower.
//  3. Soiling: dirt up to the height of each column, and rock up to a level that a noise map sets a little above or below it.
//  4. Carving: worms that turn the rock they pass through into air. Each step of a worm has a 70% chance of carving.
//  5. Ores: coal, iron and gold worms that turn the rock they pass through into ore.
//  6. Watering: the air of the sea level (y = 31) that is reachable from the edges of the level, and from random points,
//     is filled with still water.
//  7. Melting: random points of the lower half of the level that are air are filled with still lava, and the water
//     under the lava they reach is turned into rock.
//  8. Growing: the top block of each column becomes grass, sand or gravel, where the block above it is air, and gravel where
//     that block is water.
//  9. Planting: trees with a trunk of 4 to 6 blocks, with their own leaves, planted on the grass.
//
//The original uses one new Random() for all of it, and it is unseeded. Here that Random is a java.util.Random seeded from
//the seed of the world (see noiseSeed() in NoiseMap.hpp), so the same seed makes the same level.
struct Classic0019ALevelGen {
	enum {
		DEPTH = 64		//LevelGen.depth: LevelGen always uses 64 high levels (Minecraft.java passes 64 too)
	};
	//Fills blocks[(y * height + z) * width + x] with the Classic ids, the layout of LevelGen.java. The arguments are in the same
	//order as generateLevel(name, width, height, depth): "width" is the X size and "height" the Z size. "blocks" must hold
	//width * height * DEPTH bytes.
	static void generateLevel(int32_t width, int32_t height, int32_t seed, uint8_t* blocks);
};
