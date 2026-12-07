#pragma once
#include <_types.h>
#include <stdint.h>

//Block ids of the Level of Minecraft Classic 0.24 Survival Test (level/tile/Tile.java). 0 is air.
//The generator works with these ids, and Classic0024LevelSource changes them to the blocks of MCPE.
enum Classic0024TileId {
	CLASSIC_0024_TILE_AIR = 0,
	CLASSIC_0024_TILE_ROCK = 1,			//Tile.rock         (id 1)
	CLASSIC_0024_TILE_GRASS = 2,			//Tile.grass        (id 2)
	CLASSIC_0024_TILE_DIRT = 3,			//Tile.dirt         (id 3)
	CLASSIC_0024_TILE_WATER = 8,			//Tile.water        (id 8): the moving water. The generator places it through the neighbor updates
	CLASSIC_0024_TILE_CALM_WATER = 9,		//Tile.calmWater    (id 9)
	CLASSIC_0024_TILE_LAVA = 10,			//Tile.lava         (id 10): the moving lava. The bottom layer of the level is made of it
	CLASSIC_0024_TILE_CALM_LAVA = 11,		//Tile.calmLava     (id 11)
	CLASSIC_0024_TILE_SAND = 12,			//Tile.sand         (id 12)
	CLASSIC_0024_TILE_GRAVEL = 13,			//Tile.gravel       (id 13)
	CLASSIC_0024_TILE_GOLD_ORE = 14,		//Tile.goldOre      (id 14)
	CLASSIC_0024_TILE_IRON_ORE = 15,		//Tile.ironOre      (id 15)
	CLASSIC_0024_TILE_COAL_ORE = 16,		//Tile.coalOre      (id 16)
	CLASSIC_0024_TILE_LOG = 17,			//Tile.log          (id 17): the trunk of the trees
	CLASSIC_0024_TILE_LEAF = 18,			//Tile.leaf         (id 18): the leaves of the trees
	CLASSIC_0024_TILE_FLOWER = 37,			//Tile.flower       (id 37): planted on the grass
	CLASSIC_0024_TILE_ROSE = 38,			//Tile.rose         (id 38): planted on the grass
	CLASSIC_0024_TILE_MUSHROOM1 = 39,		//Tile.mushroom1    (id 39): planted in the caves, on the rock
	CLASSIC_0024_TILE_MUSHROOM2 = 40		//Tile.mushroom2    (id 40): planted in the caves, on the rock
};

//1:1 port of the terrain generator of Minecraft Classic 0.24 Survival Test: LevelGen.generateLevel() (level/levelgen/LevelGen.java)
//of that version, with its noise (level/levelgen/synth/Distort, PerlinNoise and ImprovedNoise), its ores, its sand and gravel, its
//lava, its flowers, its mushrooms and its trees (Level.maybeGrowTree() of Level.java, which the original calls from LevelGen).
//
//Classic 0.24 Survival Test makes its level with Minecraft.java's generateLevel(width, 128 << n, 128 << n, 64): 128 x 128,
//256 x 256 or 512 x 512 blocks of ground and 64 high (Small, Normal and Huge). The generator fills all of it, in this order:
//  1. Raising: two Distort maps and one PerlinNoise (6 octaves) give the height of every column. The heights of the columns
//     below the sea level are multiplied by 0.8.
//  2. Eroding: two more Distort maps make some of the columns higher or lower.
//  3. Soiling: dirt up to the height of each column, and rock up to a level that a noise map sets a little above or below it.
//  4. Carving: worms that turn the rock they pass through into air.
//  5. Ores: coal, iron and gold worms that turn the rock they pass through into ore.
//  6. Watering: the air of the sea level (y = 31) that is reachable from the edges of the level, and from random points,
//     is filled with still water.
//  7. Melting: random points of the lower half of the level that are air are filled with still lava.
//  8. Growing: sand and gravel near the sea level, and grass elsewhere, on the top block of each column.
//  9. Planting: flowers, roses and mushrooms, and then the trees, which go through the same block updates as the original.
//
//The original creates its Random objects with new Random(), which are unseeded. Here they are java.util.Random objects seeded
//from the seed of the world (see noiseSeed() in NoiseMap.hpp): one for LevelGen (index 0) and one for the Level that grows the
//trees (index 1). So the same seed makes the same level. Mob spawning is not part of the terrain, so the mobs of the original
//are not made here (they come from the natural spawn, like in the other generators).
struct Classic0024LevelGen {
	enum {
		DEPTH = 64,		//LevelGen.depth: LevelGen always uses 64 high levels (Minecraft.java passes 64 too)
		WATER_LEVEL = 32	//LevelGen.waterLevel
	};
	//Fills blocks[(y * height + z) * width + x] with the Classic ids, the layout of LevelGen.java. The arguments are in the same
	//order as generateLevel(name, width, height, depth): "width" is the X size and "height" the Z size. "blocks" must hold
	//width * height * DEPTH bytes.
	static void generateLevel(int32_t width, int32_t height, int32_t seed, uint8_t* blocks);
};
