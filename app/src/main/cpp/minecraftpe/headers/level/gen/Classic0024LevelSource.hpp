#pragma once
#include <level/gen/ChunkSource.hpp>
#include <level/gen/TerrainGenerator.hpp>
#include <vector>

struct Level;

//Terrain of Minecraft Classic 0.24 Survival Test: Classic0024LevelGen::generateLevel() of LevelGen.java (see Classic0024LevelGen.hpp).
//
//Classic 0.24 Survival Test makes its level with generateLevel(name, width, height, depth) and generates all of it when it is
//created. This source does the same: the whole world is generated in the constructor, and create() copies every chunk out of it.
//The trees, the flowers, the mushrooms and the ores are already in that world, so postProcess() does nothing. The world has the
//void around it, and blocks only exist from y = 0 to y = 63.
//
//The size of the world is Small (128 x 128 x 64), Normal (256 x 256 x 64) or Huge (512 x 512 x 64), see TerrainSize.
//
//The Classic blocks become MCPE blocks with the same id: the flowers are Tile::flower and Tile::rose, the mushrooms are Tile::mushroom1
//and Tile::mushroom2, the trunk and the leaves are Tile::treeTrunk and Tile::leaves, and the water and the lava of the generator are
//Tile::water and Tile::lava (the moving ones, which flow) or Tile::calmWater and Tile::calmLava (the still ones).
//
//Like the other generators, the random numbers come from the seed of the world, so the same seed makes the same world.
struct Classic0024LevelSource : ChunkSource{
	struct Level* level;
	int32_t width;			//X size of the world
	int32_t length;			//Z size of the world (the height of LevelGen.java)
	int32_t depth;			//Y size of the world
	//The whole world with the layout of LevelGen.java: classicBlocks[(y * length + z) * width + x], with the Classic ids
	std::vector<uint8_t> classicBlocks;

	Classic0024LevelSource(struct Level*, int32_t seed, int32_t width, int32_t length);

	virtual ~Classic0024LevelSource();
	virtual bool_t hasChunk(int32_t, int32_t);
	virtual struct LevelChunk* getChunk(int32_t, int32_t);
	virtual struct LevelChunk* create(int32_t, int32_t);
	virtual void postProcess(struct ChunkSource*, int32_t, int32_t);
	virtual bool_t tick();
	virtual bool_t shouldSave();
	virtual std::vector<Biome::MobSpawnerData> getMobsAt(const struct MobCategory&, int32_t, int32_t, int32_t);
	virtual std::string gatherStats();
};
