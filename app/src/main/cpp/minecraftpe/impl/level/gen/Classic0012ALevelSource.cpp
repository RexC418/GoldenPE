#include <level/gen/Classic0012ALevelSource.hpp>
#include <level/gen/Classic0012ALevelGen.hpp>
#include <level/BiomeSource.hpp>
#include <level/Level.hpp>
#include <level/MobSpawner.hpp>
#include <level/chunk/LevelChunk.hpp>
#include <tile/Tile.hpp>
#include <string.h>

Classic0012ALevelSource::Classic0012ALevelSource(struct Level* level, int32_t seed) {
	this->level = level;
	//Level(256, 256, 64) of Minecraft.java and of the Level constructor, the same size as RubyDung
	this->classicBlocks.resize((size_t)RD132211::WIDTH * (size_t)RD132211::LENGTH * (size_t)RD132211::DEPTH);
	Classic0012ALevelGen::generateLevel(RD132211::WIDTH, RD132211::LENGTH, RD132211::DEPTH, seed, &this->classicBlocks[0]);
}
Classic0012ALevelSource::~Classic0012ALevelSource() {
}
bool_t Classic0012ALevelSource::hasChunk(int32_t x, int32_t z) {
	return 1;
}
struct LevelChunk* Classic0012ALevelSource::getChunk(int32_t chunkX, int32_t chunkZ) {
	return this->create(chunkX, chunkZ);
}
struct LevelChunk* Classic0012ALevelSource::create(int32_t chunkX, int32_t chunkZ) {
	//A chunk of MCPE is 16 x 128 x 16 blocks, stored as blocks[(x << 11) | (z << 7) | y]
	uint8_t* blocks = new uint8_t[0x8000u];
	memset(blocks, 0, 0x8000u);

	//MCPE block of every Classic id that the generator makes (0 is air)
	uint8_t mcpeIds[CLASSIC_0012A_TILE_CALM_LAVA + 1];
	memset(mcpeIds, 0, sizeof(mcpeIds));
	mcpeIds[CLASSIC_0012A_TILE_ROCK] = (uint8_t)Tile::rock->blockID;
	mcpeIds[CLASSIC_0012A_TILE_GRASS] = (uint8_t)Tile::grass->blockID;
	mcpeIds[CLASSIC_0012A_TILE_DIRT] = (uint8_t)Tile::dirt->blockID;
	mcpeIds[CLASSIC_0012A_TILE_CALM_WATER] = (uint8_t)Tile::calmWater->blockID;
	mcpeIds[CLASSIC_0012A_TILE_CALM_LAVA] = (uint8_t)Tile::calmLava->blockID;

	for(int32_t x = 0; x < 16; ++x) {
		for(int32_t z = 0; z < 16; ++z) {
			int32_t worldX = chunkX * 16 + x;
			int32_t worldZ = chunkZ * 16 + z;
			if(worldX < 0 || worldX >= RD132211::WIDTH || worldZ < 0 || worldZ >= RD132211::LENGTH) continue;
			uint8_t* column = &blocks[(x << 11) | (z << 7)];
			for(int32_t y = 0; y < RD132211::DEPTH; ++y) {
				column[y] = mcpeIds[this->classicBlocks[(y * RD132211::LENGTH + worldZ) * RD132211::WIDTH + worldX]];
			}
		}
	}

	LevelChunk* chunk = new LevelChunk(this->level, blocks, chunkX, chunkZ);
	chunk->recalcHeightmap();
	return chunk;
}
void Classic0012ALevelSource::postProcess(struct ChunkSource*, int32_t, int32_t) {
	//Classic 0.0.12a only has the terrain: no trees, ores or other features
}
bool_t Classic0012ALevelSource::tick() {
	return 0;
}
bool_t Classic0012ALevelSource::shouldSave() {
	return 1;
}
std::vector<Biome::MobSpawnerData> Classic0012ALevelSource::getMobsAt(const struct MobCategory& category, int32_t x, int32_t y, int32_t z) {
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
std::string Classic0012ALevelSource::gatherStats() {
	return "Classic0012ALevelSource";
}
