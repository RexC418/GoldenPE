#pragma once
#include <level/gen/ChunkSource.hpp>
#include <level/Level.hpp>
#include <level/chunk/LevelChunk.hpp>
#include <level/storage/chunk/ChunkStorage.hpp>

struct ChunkStorage;
struct LevelChunk;
struct Level;

//The chunks of the world are the ones inside the walls of the level (chunksX x chunksZ, see Level::createChunkSource). The chunks outside
//of them are the emptyChunk, which is Invisible Bedrock (MCPE 0.8.1) or the void (RubyDung and Classic 0.0.3a), see EmptyLevelChunk.
//MCPE 0.8.1's worlds are 16 x 16 chunks (256 x 256 blocks). The worlds of Classic 0.0.12a and later have the size of their terrain,
//up to 32 x 32 chunks (512 x 512 blocks), so the chunk of each position of the world has its own slot in chunks[].

struct ChunkCache: ChunkSource
{
	int8_t field_4;
	int32_t lastChunkX, lastChunkZ;
	LevelChunk* emptyChunk;
	ChunkSource* generatorSource;
	ChunkStorage* chunkStorage;
	static const int32_t MAX_SLOTS = 32 * 32; //the chunks of the biggest world, 512 x 512 blocks
	LevelChunk* chunks[MAX_SLOTS];
	Level* level;
	LevelChunk* lastChunk;
	int32_t chunksX, chunksZ; //size of the world in chunks

	//true for the chunks of the world. The others are outside of its walls
	bool_t isInWorld(int32_t x, int32_t z) const {
		return x >= 0 && z >= 0 && x < this->chunksX && z < this->chunksZ;
	}
	//Slot of chunks[] of a chunk of the world (see isInWorld)
	int32_t slotOf(int32_t x, int32_t z) const {
		return z * this->chunksX + x;
	}
	int32_t getSlotCount() const {
		return this->chunksX * this->chunksZ;
	}

	virtual ~ChunkCache() {
		if (this->generatorSource) {
			delete this->generatorSource;
		}
		if (this->emptyChunk) {
			delete this->emptyChunk;
		}
		for (int32_t i = 0; i != this->getSlotCount(); ++i) {
			LevelChunk* lc = this->chunks[i];
			if (lc) {
				lc->deleteBlockData();
				lc = this->chunks[i];
				if (lc) {
					delete lc;
				}
			}
		}
	}
	virtual bool_t hasChunk(int32_t x, int32_t z) {
		if (!this->isInWorld(x, z) || x == this->lastChunkX && z == this->lastChunkZ && this->lastChunk) {
			return 1;
		}
		LevelChunk* c = this->chunks[this->slotOf(x, z)];
		if(c) return c == this->emptyChunk || c->isAt(x, z);
		return 0;
	}
	virtual LevelChunk* getChunk(int32_t x, int32_t z) {
		LevelChunk* result; // r0
		int32_t v7; // r9
		LevelChunk* v9; // r0
		LevelChunk* v10; // r7
		ChunkStorage* chunkStorage; // r0
		ChunkStorage* v12; // r0
		LevelChunk* emptyChunk; // r7
		ChunkSource* generatorSource; // r0
		LevelChunk* v16; // r0
		if (x != this->lastChunkX || z != this->lastChunkZ || (result = this->lastChunk) == 0) {
			if (!this->isInWorld(x, z)) {
				return this->emptyChunk;
			}
			v7 = this->slotOf(x, z);
			if (this->hasChunk(x, z)) {
				goto LABEL_48;
			}
			v9 = this->chunks[v7];
			if (v9) {
				v9->unload();
				v10 = this->chunks[v7];
				if (!this->chunkStorage) {
					v10->field_250 = this->level->getTime();
					this->chunkStorage->save(this->level, v10);
				}
				chunkStorage = this->chunkStorage;
				if (chunkStorage) {
					chunkStorage->saveEntities(this->level, this->chunks[v7]);
				}
			}
			v12 = this->chunkStorage;
			if (v12 && this->isInWorld(x, z)) {
				emptyChunk = (LevelChunk*) (v12->load(this->level, x, z));
				if (!emptyChunk) {
					goto LABEL_19;
				}
				emptyChunk->field_250 = this->level->getTime();
			} else {
				emptyChunk = this->emptyChunk;
				if (!emptyChunk) {
					LABEL_19: generatorSource = this->generatorSource;
					if (generatorSource) {
						emptyChunk = (LevelChunk*) (generatorSource->getChunk(x, z));
					} else {
						emptyChunk = this->emptyChunk;
					}
				}
			}
			this->chunks[v7] = emptyChunk; // this->chunks[v7]
			emptyChunk->lightLava();
			v16 = this->chunks[v7];
			if (v16) {
				v16->load();
			}
			if (!this->chunks[v7]->decorated && this->hasChunk(x + 1, z + 1) && this->hasChunk(x, z + 1) && this->hasChunk(x + 1, z)) {
				this->postProcess(this, x, z);
			}
			if (this->hasChunk(x - 1, z) && !this->getChunk(x - 1, z)->decorated && this->hasChunk(x - 1, z + 1) && this->hasChunk(x, z + 1) && this->hasChunk(x - 1, z)) {
				this->postProcess(this, x - 1, z);
			}
			if (this->hasChunk(x, z - 1) && !this->getChunk(x, z - 1)->decorated && this->hasChunk(x + 1, z - 1) && this->hasChunk(x, z - 1) && this->hasChunk(x + 1, z)) {
				this->postProcess(this, x, z - 1);
			}
			if (this->hasChunk(x - 1, z - 1) && !this->getChunk(x - 1, z - 1)->decorated && this->hasChunk(x - 1, z - 1) && this->hasChunk(x, z - 1) && this->hasChunk(x - 1, z)) {
				this->postProcess(this, x - 1, z - 1);
			}
			LABEL_48: this->lastChunkX = x;
			this->lastChunkZ = z;
			result = this->chunks[v7];
			this->lastChunk = result;
		}
		return result;
	}
	virtual LevelChunk* create(int32_t x, int32_t z) {
		return this->getChunk(x, z);
	}
	virtual void postProcess(ChunkSource* a2, int32_t x, int32_t z) {
		LevelChunk* v8; // r0
		LevelChunk* v9; // r5
		Level* level; // r2
		bool_t isClientMaybe; // r9
		if (this->isInWorld(x, z)) {
			v8 = this->getChunk(x, z);
			v9 = v8;
			if (!v8->decorated) {
				v8->decorated = 1;
				if (this->generatorSource) {
					level = this->level;
					isClientMaybe = level->isClient;
					level->isClient = 0;
					this->generatorSource->postProcess(a2, x, z);
					v9->clearUpdateMap();
					this->level->isClient = isClientMaybe;
				}
			}
		}
	}
	virtual bool_t tick() {
		if (this->chunkStorage) {
			this->chunkStorage->tick();
		}
		return this->generatorSource->tick();
	}
	virtual bool_t shouldSave() {
		return 1;
	}
	virtual void saveAll(bool_t a2) {
		if (this->chunkStorage) {
			std::vector<LevelChunk*> v8;
			//Only the chunks of the world that are loaded are saved: the chunks of the world are the ones of its size (see createChunkSource),
			//and the positions outside of it are the emptyChunk, which has no blocks to save (saving it was the crash of the 32x512 and 128x128 worlds)
			for (int32_t i = 0; i != this->getSlotCount(); ++i) {
				LevelChunk* chunk = this->chunks[i];
				if (chunk && chunk != this->emptyChunk && (!a2 || chunk->shouldSave(0))) {
					v8.push_back(chunk);
				}
			}
			this->chunkStorage->saveAll(this->level, v8);
		}
	}
	virtual std::vector<Biome::MobSpawnerData> getMobsAt(const MobCategory& a3, int32_t a4, int32_t a5, int32_t a6) {
		return this->generatorSource->getMobsAt(a3, a4, a5, a6);
	}
	virtual std::string gatherStats() {
		return "ChunkCache: 1024";
	}
};
