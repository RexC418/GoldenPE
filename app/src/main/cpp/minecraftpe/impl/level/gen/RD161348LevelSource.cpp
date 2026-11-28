#include <level/gen/RD161348LevelSource.hpp>
#include <level/BiomeSource.hpp>
#include <level/Level.hpp>
#include <level/MobSpawner.hpp>
#include <level/chunk/LevelChunk.hpp>
#include <tile/Tile.hpp>
#include <util/JavaRandom.hpp>
#include <string.h>
#include <vector>

//PerlinNoiseFilter.read(width, height) of rd-161348, line by line
static void perlinNoiseFilterRead(int64_t seed, int32_t levels, int32_t width, int32_t height, int32_t* out) {
	JavaRandom random(seed);
	const int32_t fuzz = 16;
	std::vector<int32_t> tmp((size_t)width * (size_t)height);
	int32_t level = levels;
	int32_t result = width >> level;

	int32_t y;
	int32_t x;
	for(y = 0; y < height; y += result) {
		for(x = 0; x < width; x += result) {
			tmp[x + y * width] = (random.nextInt(256) - 128) * fuzz;
		}
	}

	for(result = width >> level; result > 1; result /= 2) {
		y = 256 * (result << level);
		x = result / 2;

		int32_t y1, x1, c, r, d, mu, ml;
		for(y1 = 0; y1 < height; y1 += result) {
			for(x1 = 0; x1 < width; x1 += result) {
				c = tmp[(x1 + 0) % width + (y1 + 0) % height * width];
				r = tmp[(x1 + result) % width + (y1 + 0) % height * width];
				d = tmp[(x1 + 0) % width + (y1 + result) % height * width];
				mu = tmp[(x1 + result) % width + (y1 + result) % height * width];
				ml = (c + d + r + mu) / 4 + random.nextInt(y * 2) - y;
				tmp[x1 + x + (y1 + x) * width] = ml;
			}
		}

		for(y1 = 0; y1 < height; y1 += result) {
			for(x1 = 0; x1 < width; x1 += result) {
				c = tmp[x1 + y1 * width];
				r = tmp[(x1 + result) % width + y1 * width];
				d = tmp[x1 + (y1 + result) % width * width];
				mu = tmp[((x1 + x) & (width - 1)) + ((y1 + x - result) & (height - 1)) * width];
				ml = tmp[((x1 + x - result) & (width - 1)) + ((y1 + x) & (height - 1)) * width];
				int32_t m = tmp[(x1 + x) % width + (y1 + x) % height * width];
				int32_t u = (c + r + m + mu) / 4 + random.nextInt(y * 2) - y;
				int32_t l = (c + d + m + ml) / 4 + random.nextInt(y * 2) - y;
				tmp[x1 + x + y1 * width] = u;
				tmp[x1 + (y1 + x) * width] = l;
			}
		}
	}

	for(y = 0; y < height; ++y) {
		for(x = 0; x < width; ++x) {
			out[x + y * width] = tmp[x % width + y % height * width] / 512 + 128;
		}
	}
}

//The Level of rd-161348 makes four filters, every one with its own new Random(). Here every one gets its own seed.
static int64_t noiseSeed(int32_t worldSeed, int32_t index) {
	return (int64_t)worldSeed ^ ((int64_t)(index + 1) * 0x9E3779B97F4A7C15LL);
}

RD161348LevelSource::RD161348LevelSource(struct Level* level, int32_t seed) {
	this->level = level;
	this->dirtHeight = new int16_t[MAP_SIZE];
	this->rockHeight = new int16_t[MAP_SIZE];
	this->generateMap(seed);
}
RD161348LevelSource::~RD161348LevelSource() {
	delete[] this->dirtHeight;
	delete[] this->rockHeight;
}
//Level.generateMap()
void RD161348LevelSource::generateMap(int32_t seed) {
	int32_t w = RD132211::WIDTH;
	int32_t h = RD132211::LENGTH;
	int32_t d = RD132211::DEPTH;
	std::vector<int32_t> heightmap1(MAP_SIZE), heightmap2(MAP_SIZE), cf(MAP_SIZE), rockMap(MAP_SIZE);
	perlinNoiseFilterRead(noiseSeed(seed, 0), 0, w, h, &heightmap1[0]);
	perlinNoiseFilterRead(noiseSeed(seed, 1), 0, w, h, &heightmap2[0]);
	perlinNoiseFilterRead(noiseSeed(seed, 2), 1, w, h, &cf[0]);
	perlinNoiseFilterRead(noiseSeed(seed, 3), 1, w, h, &rockMap[0]);

	for(int32_t x = 0; x < w; ++x) {
		for(int32_t z = 0; z < h; ++z) {
			int32_t dh1 = heightmap1[x + z * w];
			int32_t dh2 = heightmap2[x + z * w];
			int32_t cfh = cf[x + z * w];
			if(cfh < 128) {
				dh2 = dh1;
			}

			int32_t dh = dh1;
			if(dh2 > dh1) {
				dh = dh2;
			}

			dh = dh / 8 + d / 3;
			int32_t rh = rockMap[x + z * w] / 8 + d / 3;
			if(rh > dh - 2) {
				rh = dh - 2;
			}
			this->dirtHeight[x + z * w] = (int16_t)dh;
			this->rockHeight[x + z * w] = (int16_t)rh;
		}
	}
}
bool_t RD161348LevelSource::hasChunk(int32_t x, int32_t z) {
	return 1;
}
struct LevelChunk* RD161348LevelSource::getChunk(int32_t chunkX, int32_t chunkZ) {
	return this->create(chunkX, chunkZ);
}
struct LevelChunk* RD161348LevelSource::create(int32_t chunkX, int32_t chunkZ) {
	//A chunk of MCPE is 16 x 128 x 16 blocks, stored as blocks[(x << 11) | (z << 7) | y]
	uint8_t* blocks = new uint8_t[0x8000u];
	memset(blocks, 0, 0x8000u);

	uint8_t rock = (uint8_t)Tile::rock->blockID; //Tile.rock of rd-161348 is the Stone block (its Cobblestone is Tile.stoneBrick)
	uint8_t dirt = (uint8_t)Tile::dirt->blockID;
	uint8_t grass = (uint8_t)Tile::grass->blockID;
	for(int32_t x = 0; x < 16; ++x) {
		for(int32_t z = 0; z < 16; ++z) {
			int32_t worldX = chunkX * 16 + x;
			int32_t worldZ = chunkZ * 16 + z;
			if(worldX < 0 || worldX >= RD132211::WIDTH || worldZ < 0 || worldZ >= RD132211::LENGTH) continue;
			int32_t dh = this->dirtHeight[worldX + worldZ * RD132211::WIDTH];
			int32_t rh = this->rockHeight[worldX + worldZ * RD132211::WIDTH];
			uint8_t* column = &blocks[(x << 11) | (z << 7)];
			for(int32_t y = 0; y < RD132211::DEPTH; ++y) {
				int32_t id = 0;
				if(y == dh) {
					id = grass;
				}
				if(y < dh) {
					id = dirt;
				}
				if(y <= rh) {
					id = rock;
				}
				column[y] = (uint8_t)id;
			}
		}
	}

	LevelChunk* chunk = new LevelChunk(this->level, blocks, chunkX, chunkZ);
	chunk->recalcHeightmap();
	return chunk;
}
void RD161348LevelSource::postProcess(struct ChunkSource*, int32_t, int32_t) {
	//rd-161348 only has the terrain: no trees, ores, caves, water...
}
bool_t RD161348LevelSource::tick() {
	return 0;
}
bool_t RD161348LevelSource::shouldSave() {
	return 1;
}
std::vector<Biome::MobSpawnerData> RD161348LevelSource::getMobsAt(const struct MobCategory& category, int32_t x, int32_t y, int32_t z) {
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
std::string RD161348LevelSource::gatherStats() {
	return "RD161348LevelSource";
}
