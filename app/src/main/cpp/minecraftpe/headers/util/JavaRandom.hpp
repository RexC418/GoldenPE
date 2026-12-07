#pragma once
#include <_types.h>
#include <stdint.h>

//java.util.Random. The generators of the Pre-Classic versions are written with it.
struct JavaRandom {
	uint64_t seed;

	JavaRandom(int64_t seed) {
		this->setSeed(seed);
	}
	void setSeed(int64_t s) {
		this->seed = ((uint64_t)s ^ 0x5DEECE66DULL) & ((1ULL << 48) - 1);
	}
	int32_t next(int32_t bits) {
		this->seed = (this->seed * 0x5DEECE66DULL + 0xBULL) & ((1ULL << 48) - 1);
		return (int32_t)(uint32_t)(this->seed >> (48 - bits));
	}
	int32_t nextInt() {
		return this->next(32);
	}
	int32_t nextInt(int32_t bound) {
		if(bound <= 0) return 0;
		if((bound & -bound) == bound) { //power of 2
			return (int32_t)(((int64_t)bound * (int64_t)this->next(31)) >> 31);
		}
		int32_t bits, val;
		do {
			bits = this->next(31);
			val = bits % bound;
		} while((int32_t)((uint32_t)bits - (uint32_t)val + (uint32_t)(bound - 1)) < 0);
		return val;
	}
	//Random.nextFloat(): next(24) / ((float)(1 << 24)). The result is in [0, 1)
	float nextFloat() {
		return (float)this->next(24) / ((float)(1 << 24));
	}
};
