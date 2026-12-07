#include <level/gen/Classic0024LevelSource.hpp>
#include <level/gen/Classic0024LevelGen.hpp>
#include <level/BiomeSource.hpp>
#include <level/Level.hpp>
#include <level/MobSpawner.hpp>
#include <level/chunk/LevelChunk.hpp>
#include <tile/Tile.hpp>
#include <string.h>

Classic0024LevelSource::Classic0024LevelSource(struct Level* level, int32_t seed, int32_t width, int32_t length) {
	this->level = level;
	this->width = width;
	this->length = length;
	this->depth = Classic0024LevelGen::DEPTH;
	this->classicBlocks.resize((size_t)width * (size_t)length * (size_t)this->depth);
	Classic0024LevelGen::generateLevel(width, length, seed, &this->classicBlocks[0]);
}
Classic0024LevelSource::~Classic0024LevelSource() {
}
bool_t Classic0024LevelSource::hasChunk(int32_t, int32_t) {
	return 1;
}
struct LevelChunk* Classic0024LevelSource::getChunk(int32_t chunkX, int32_t chunkZ) {
	return this->create(chunkX, chunkZ);
}
struct LevelChunk* Classic0024LevelSource::create(int32_t chunkX, int32_t chunkZ) {
	//A chunk of MCPE is 16 x 128 x 16 blocks, stored as blocks[(x << 11) | (z << 7) | y]
	uint8_t* blocks = new uint8_t[0x8000u];
	memset(blocks, 0, 0x8000u);

	//MCPE block of every Classic id that the generator makes (0 is air). The ids are the same, but the table is written out
	//so that a change in the ids of MCPE is noticed.
	uint8_t mcpeIds[CLASSIC_0024_TILE_MUSHROOM2 + 1];
	memset(mcpeIds, 0, sizeof(mcpeIds));
	mcpeIds[CLASSIC_0024_TILE_ROCK] = (uint8_t)Tile::rock->blockID;
	mcpeIds[CLASSIC_0024_TILE_GRASS] = (uint8_t)Tile::grass->blockID;
	mcpeIds[CLASSIC_0024_TILE_DIRT] = (uint8_t)Tile::dirt->blockID;
	mcpeIds[CLASSIC_0024_TILE_WATER] = (uint8_t)Tile::water->blockID;
	mcpeIds[CLASSIC_0024_TILE_CALM_WATER] = (uint8_t)Tile::calmWater->blockID;
	mcpeIds[CLASSIC_0024_TILE_LAVA] = (uint8_t)Tile::lava->blockID;
	mcpeIds[CLASSIC_0024_TILE_CALM_LAVA] = (uint8_t)Tile::calmLava->blockID;
	mcpeIds[CLASSIC_0024_TILE_SAND] = (uint8_t)Tile::sand->blockID;
	mcpeIds[CLASSIC_0024_TILE_GRAVEL] = (uint8_t)Tile::gravel->blockID;
	mcpeIds[CLASSIC_0024_TILE_GOLD_ORE] = (uint8_t)Tile::goldOre->blockID;
	mcpeIds[CLASSIC_0024_TILE_IRON_ORE] = (uint8_t)Tile::ironOre->blockID;
	mcpeIds[CLASSIC_0024_TILE_COAL_ORE] = (uint8_t)Tile::coalOre->blockID;
	mcpeIds[CLASSIC_0024_TILE_LOG] = (uint8_t)Tile::treeTrunk->blockID;
	mcpeIds[CLASSIC_0024_TILE_LEAF] = (uint8_t)Tile::leaves->blockID;
	mcpeIds[CLASSIC_0024_TILE_FLOWER] = (uint8_t)Tile::flower->blockID;
	mcpeIds[CLASSIC_0024_TILE_ROSE] = (uint8_t)Tile::rose->blockID;
	mcpeIds[CLASSIC_0024_TILE_MUSHROOM1] = (uint8_t)Tile::mushroom1->blockID;
	mcpeIds[CLASSIC_0024_TILE_MUSHROOM2] = (uint8_t)Tile::mushroom2->blockID;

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
void Classic0024LevelSource::postProcess(struct ChunkSource*, int32_t, int32_t) {
	//The trees, the flowers, the mushrooms and the ores of Classic 0.24 Survival Test are already in the world made by the generator
}
bool_t Classic0024LevelSource::tick() {
	return 0;
}
bool_t Classic0024LevelSource::shouldSave() {
	return 1;
}
std::vector<Biome::MobSpawnerData> Classic0024LevelSource::getMobsAt(const struct MobCategory& category, int32_t x, int32_t, int32_t z) {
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
std::string Classic0024LevelSource::gatherStats() {
	return "Classic0024LevelSource";
}
