#include <level/gen/Classic0013ALevelSource.hpp>
#include <level/gen/Classic0013ALevelGen.hpp>
#include <level/BiomeSource.hpp>
#include <level/Level.hpp>
#include <level/MobSpawner.hpp>
#include <level/chunk/LevelChunk.hpp>
#include <tile/Tile.hpp>
#include <string.h>

Classic0013ALevelSource::Classic0013ALevelSource(struct Level* level, int32_t seed, int32_t width, int32_t length, int32_t depth) {
	this->level = level;
	this->width = width;
	this->length = length;
	this->depth = depth;
	this->classicBlocks.resize((size_t)width * (size_t)length * (size_t)depth);
	Classic0013ALevelGen::generateLevel(width, length, depth, seed, &this->classicBlocks[0]);
}
Classic0013ALevelSource::~Classic0013ALevelSource() {
}
bool_t Classic0013ALevelSource::hasChunk(int32_t x, int32_t z) {
	return 1;
}
struct LevelChunk* Classic0013ALevelSource::getChunk(int32_t chunkX, int32_t chunkZ) {
	return this->create(chunkX, chunkZ);
}
struct LevelChunk* Classic0013ALevelSource::create(int32_t chunkX, int32_t chunkZ) {
	//A chunk of MCPE is 16 x 128 x 16 blocks, stored as blocks[(x << 11) | (z << 7) | y]
	uint8_t* blocks = new uint8_t[0x8000u];
	memset(blocks, 0, 0x8000u);

	//MCPE block of every Classic id that the generator makes (0 is air)
	uint8_t mcpeIds[CLASSIC_0013A_TILE_CALM_LAVA + 1];
	memset(mcpeIds, 0, sizeof(mcpeIds));
	mcpeIds[CLASSIC_0013A_TILE_ROCK] = (uint8_t)Tile::rock->blockID;
	mcpeIds[CLASSIC_0013A_TILE_GRASS] = (uint8_t)Tile::grass->blockID;
	mcpeIds[CLASSIC_0013A_TILE_DIRT] = (uint8_t)Tile::dirt->blockID;
	mcpeIds[CLASSIC_0013A_TILE_CALM_WATER] = (uint8_t)Tile::calmWater->blockID;
	mcpeIds[CLASSIC_0013A_TILE_CALM_LAVA] = (uint8_t)Tile::calmLava->blockID;

	for(int32_t x = 0; x < 16; ++x) {
		for(int32_t z = 0; z < 16; ++z) {
			int32_t worldX = chunkX * 16 + x;
			int32_t worldZ = chunkZ * 16 + z;
			if(worldX < 0 || worldX >= this->width || worldZ < 0 || worldZ >= this->length) continue;
			uint8_t* column = &blocks[(x << 11) | (z << 7)];
			for(int32_t y = 0; y < this->depth; ++y) {
				column[y] = mcpeIds[this->classicBlocks[(y * this->length + worldZ) * this->width + worldX]];
			}
		}
	}

	LevelChunk* chunk = new LevelChunk(this->level, blocks, chunkX, chunkZ);
	chunk->recalcHeightmap();
	return chunk;
}
void Classic0013ALevelSource::postProcess(struct ChunkSource*, int32_t, int32_t) {
	//Classic 0.0.13a only has the terrain: no trees, ores or other features
}
bool_t Classic0013ALevelSource::tick() {
	return 0;
}
bool_t Classic0013ALevelSource::shouldSave() {
	return 1;
}
std::vector<Biome::MobSpawnerData> Classic0013ALevelSource::getMobsAt(const struct MobCategory& category, int32_t x, int32_t y, int32_t z) {
	//Mob spawning is not part of the terrain, so it works like in the other generators
	BiomeSource* bs = this->level->getBiomeSource();
	if(bs) {
		Biome* biome = bs->getBiome(x, z);
		if(biome) {
			return std::vector<Biome::MobSpawnerData>(*biome->getMobs(category));
		}
	}
	return std::vector<Biome::MobSpawnerData>();
}
std::string Classic0013ALevelSource::gatherStats() {
	return "Classic0013ALevelSource";
}
