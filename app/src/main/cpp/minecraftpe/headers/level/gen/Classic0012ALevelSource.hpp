#pragma once
#include <level/gen/ChunkSource.hpp>
#include <level/gen/TerrainGenerator.hpp>
#include <vector>

struct Level;

//Terrain of Minecraft Classic 0.0.12a: Classic0012ALevelGen::generateLevel() of level/Level.java (see Classic0012ALevelGen.hpp).
//
//Classic 0.0.12a makes its level with new Level(256, 256, 64), the same size as RubyDung, and generates all of it when it is
//created. This source does the same: the whole world is generated in the constructor, and create() copies every chunk out of
//it. The world has the void around it, and blocks only exist from y = 0 to y = 63.
//
//The Classic blocks become MCPE blocks: rock, grass and dirt are Tile::rock, Tile::grass and Tile::dirt, and the water and the
//lava of the generator are Tile::calmWater and Tile::calmLava (still water and still lava, which do not flow, as in Classic).
//There are no trees, ores or other features: Classic 0.0.12a has none.
//
//Like the other generators, the random numbers come from the seed of the world, so the same seed makes the same world.
struct Classic0012ALevelSource : ChunkSource{
	struct Level* level;
	//The whole world with the layout of Level.java: classicBlocks[(y * 256 + z) * 256 + x], with the Classic ids
	std::vector<uint8_t> classicBlocks;

	Classic0012ALevelSource(struct Level*, int32_t seed);

	virtual ~Classic0012ALevelSource();
	virtual bool_t hasChunk(int32_t, int32_t);
	virtual struct LevelChunk* getChunk(int32_t, int32_t);
	virtual struct LevelChunk* create(int32_t, int32_t);
	virtual void postProcess(struct ChunkSource*, int32_t, int32_t);
	virtual bool_t tick();
	virtual bool_t shouldSave();
	virtual std::vector<Biome::MobSpawnerData> getMobsAt(const struct MobCategory&, int32_t, int32_t, int32_t);
	virtual std::string gatherStats();
};
