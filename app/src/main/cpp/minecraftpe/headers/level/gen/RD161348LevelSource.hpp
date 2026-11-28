#pragma once
#include <level/gen/ChunkSource.hpp>
#include <level/gen/TerrainGenerator.hpp>

struct Level;

//1:1 port of the terrain generator of Minecraft Pre-Classic rd-161348 (Level.generateMap() and PerlinNoiseFilter.java).
//
//The world is 256 x 64 x 256 blocks. Four Perlin noise height maps (2 of level 0 and 2 of level 1) decide, for every
//column, how high the dirt (topped by one grass block) and the stone are.
//
//rd-161348 uses new Random() (seeded with the time) for the noise, so every world is different. Here java.util.Random
//is seeded from the seed of the MCPE world, so the same seed makes the same world (as it has to be, because chunks
//that were never saved are generated again every time the world is loaded).
struct RD161348LevelSource : ChunkSource{
	enum {
		MAP_SIZE = RD132211::WIDTH * RD132211::LENGTH
	};
	struct Level* level;
	int16_t* dirtHeight; //"dh" of Level.generateMap, per column (x + z * 256)
	int16_t* rockHeight; //"rh" of Level.generateMap, per column

	RD161348LevelSource(struct Level*, int32_t seed);

	void generateMap(int32_t seed);

	virtual ~RD161348LevelSource();
	virtual bool_t hasChunk(int32_t, int32_t);
	virtual struct LevelChunk* getChunk(int32_t, int32_t);
	virtual struct LevelChunk* create(int32_t, int32_t);
	virtual void postProcess(struct ChunkSource*, int32_t, int32_t);
	virtual bool_t tick();
	virtual bool_t shouldSave();
	virtual std::vector<Biome::MobSpawnerData> getMobsAt(const struct MobCategory&, int32_t, int32_t, int32_t);
	virtual std::string gatherStats();
};
