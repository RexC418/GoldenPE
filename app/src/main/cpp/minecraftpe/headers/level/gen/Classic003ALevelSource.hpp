#pragma once
#include <level/gen/ChunkSource.hpp>
#include <level/gen/TerrainGenerator.hpp>
#include <vector>

struct Level;

//1:1 port of the terrain generator of Minecraft Classic 0.0.3a (level/LevelGen.java and level/NoiseMap.java), see ClassicLevelGen.hpp.
//
//Classic 0.0.3a makes its level with new Level(256, 256, 64), the same size as RubyDung, and generates all of it when it is
//created. This source does the same: the whole world is generated in the constructor, and create() copies every chunk out of
//it. The world has the void around it, and blocks only exist from y = 0 to y = 63.
//
//The Classic blocks (rock, grass, dirt) become Tile::rock, Tile::grass and Tile::dirt, the same as in rd-161348. The generator
//makes no water, sand, trees or ores, so there are none here either.
//
//Like rd-161348, every random source is seeded from the seed of the world, so the same seed makes the same world.
struct Classic003ALevelSource : ChunkSource{
	struct Level* level;
	//The whole world with the layout of Level.java: classicBlocks[(y * 256 + z) * 256 + x], with the Classic ids
	std::vector<uint8_t> classicBlocks;

	Classic003ALevelSource(struct Level*, int32_t seed);

	virtual ~Classic003ALevelSource();
	virtual bool_t hasChunk(int32_t, int32_t);
	virtual struct LevelChunk* getChunk(int32_t, int32_t);
	virtual struct LevelChunk* create(int32_t, int32_t);
	virtual void postProcess(struct ChunkSource*, int32_t, int32_t);
	virtual bool_t tick();
	virtual bool_t shouldSave();
	virtual std::vector<Biome::MobSpawnerData> getMobsAt(const struct MobCategory&, int32_t, int32_t, int32_t);
	virtual std::string gatherStats();
};
