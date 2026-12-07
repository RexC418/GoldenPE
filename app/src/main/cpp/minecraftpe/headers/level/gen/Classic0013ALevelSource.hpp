#pragma once
#include <level/gen/ChunkSource.hpp>
#include <level/gen/TerrainGenerator.hpp>
#include <vector>

struct Level;

//Terrain of Minecraft Classic 0.0.13a: Classic0013ALevelGen::generateLevel() of LevelGen.java (see Classic0013ALevelGen.hpp).
//
//Classic 0.0.13a makes its level with generateLevel(width, height, depth) and generates all of it when it is created. This
//source does the same: the whole world is generated in the constructor, and create() copies every chunk out of it. The world
//has the void around it, and blocks only exist from y = 0 to y = depth - 1 (63).
//
//The size of the world is the default one (256 x 256 x 64) or the long one (32 x 512 x 64), see TerrainSize.
//
//The Classic blocks become MCPE blocks: rock, grass and dirt are Tile::rock, Tile::grass and Tile::dirt, and the water and the
//lava of the generator are Tile::calmWater and Tile::calmLava (still water and still lava, which do not flow, as in Classic).
//There are no trees, ores or other features: Classic 0.0.13a has none.
//
//Like the other generators, the random numbers come from the seed of the world, so the same seed makes the same world.
struct Classic0013ALevelSource : ChunkSource{
	struct Level* level;
	int32_t width;			//X size of the world
	int32_t length;			//Z size of the world (the height of LevelGen.java)
	int32_t depth;			//Y size of the world
	//The whole world with the layout of LevelGen.java: classicBlocks[(y * length + z) * width + x], with the Classic ids
	std::vector<uint8_t> classicBlocks;

	Classic0013ALevelSource(struct Level*, int32_t seed, int32_t width, int32_t length, int32_t depth);

	virtual ~Classic0013ALevelSource();
	virtual bool_t hasChunk(int32_t, int32_t);
	virtual struct LevelChunk* getChunk(int32_t, int32_t);
	virtual struct LevelChunk* create(int32_t, int32_t);
	virtual void postProcess(struct ChunkSource*, int32_t, int32_t);
	virtual bool_t tick();
	virtual bool_t shouldSave();
	virtual std::vector<Biome::MobSpawnerData> getMobsAt(const struct MobCategory&, int32_t, int32_t, int32_t);
	virtual std::string gatherStats();
};
