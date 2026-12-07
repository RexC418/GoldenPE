#include <level/gen/Classic003ALevelSource.hpp>
#include <level/gen/ClassicLevelGen.hpp>
#include <level/BiomeSource.hpp>
#include <level/Level.hpp>
#include <level/MobSpawner.hpp>
#include <level/chunk/LevelChunk.hpp>
#include <tile/Tile.hpp>
#include <string.h>

Classic003ALevelSource::Classic003ALevelSource(struct Level* level, int32_t seed) {
	this->level = level;
	this->classicBlocks.resize((size_t)RD132211::WIDTH * (size_t)RD132211::LENGTH * (size_t)RD132211::DEPTH);
	ClassicLevelGen::generateMap(RD132211::WIDTH, RD132211::LENGTH, RD132211::DEPTH, seed, &this->classicBlocks[0]);
}
Classic003ALevelSource::~Classic003ALevelSource() {
}
bool_t Classic003ALevelSource::hasChunk(int32_t x, int32_t z) {
	return 1;
}
struct LevelChunk* Classic003ALevelSource::getChunk(int32_t chunkX, int32_t chunkZ) {
	return this->create(chunkX, chunkZ);
}
struct LevelChunk* Classic003ALevelSource::create(int32_t chunkX, int32_t chunkZ) {
	//A chunk of MCPE is 16 x 128 x 16 blocks, stored as blocks[(x << 11) | (z << 7) | y]
	uint8_t* blocks = new uint8_t[0x8000u];
	memset(blocks, 0, 0x8000u);

	uint8_t rock = (uint8_t)Tile::rock->blockID;
	uint8_t dirt = (uint8_t)Tile::dirt->blockID;
	uint8_t grass = (uint8_t)Tile::grass->blockID;
	for(int32_t x = 0; x < 16; ++x) {
		for(int32_t z = 0; z < 16; ++z) {
			int32_t worldX = chunkX * 16 + x;
			int32_t worldZ = chunkZ * 16 + z;
			if(worldX < 0 || worldX >= RD132211::WIDTH || worldZ < 0 || worldZ >= RD132211::LENGTH) continue;
			uint8_t* column = &blocks[(x << 11) | (z << 7)];
			for(int32_t y = 0; y < RD132211::DEPTH; ++y) {
				uint8_t classicId = this->classicBlocks[(y * RD132211::LENGTH + worldZ) * RD132211::WIDTH + worldX];
				uint8_t id = 0;
				if(classicId == CLASSIC_TILE_ROCK) id = rock;
				else if(classicId == CLASSIC_TILE_GRASS) id = grass;
				else if(classicId == CLASSIC_TILE_DIRT) id = dirt;
				column[y] = id;
			}
		}
	}

	LevelChunk* chunk = new LevelChunk(this->level, blocks, chunkX, chunkZ);
	chunk->recalcHeightmap();
	return chunk;
}
void Classic003ALevelSource::postProcess(struct ChunkSource*, int32_t, int32_t) {
	//Classic 0.0.3a only has the terrain: no trees, ores, caves filled with water...
}
bool_t Classic003ALevelSource::tick() {
	return 0;
}
bool_t Classic003ALevelSource::shouldSave() {
	return 1;
}
std::vector<Biome::MobSpawnerData> Classic003ALevelSource::getMobsAt(const struct MobCategory& category, int32_t x, int32_t y, int32_t z) {
	//Mob spawning is not part of the terrain, so it works like in the original generator
	BiomeSource* bs = this->level->getBiomeSource();
	if(bs) {
		Biome* biome = bs->getBiome(x, z);
		if(biome) {
			return std::vector<Biome::MobSpawnerData>(*biome->getMobs(category));
		}
	}
	return std::vector<Biome::MobSpawnerData>();
}
std::string Classic003ALevelSource::gatherStats() {
	return "Classic003ALevelSource";
}
