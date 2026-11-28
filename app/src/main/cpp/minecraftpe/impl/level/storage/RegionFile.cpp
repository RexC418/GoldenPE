#include <level/storage/RegionFile.hpp>
#include <BitStream.h>

//chunks.dat: a table of 1024 entries ((first sector << 8) | amount of sectors) followed by the 4096 bytes sectors.
//Every chunk is saved as [int32 size + 4][data] starting at its first sector.
//stdMap has one entry for every sector of the file: 1 = free, 0 = used.
//
//The writeChunk() that came with the decompiled code marked the sectors of the map one position off, so every chunk that
//was saved after the first one got the same first sector. They overwrote each other and, when the world was loaded
//again, every chunk was read as the last chunk that had been saved.

RegionFile::RegionFile(const std::string& a2) {
	this->fileRaw = 0;
	this->path2file = a2;
	this->path2file += "/";
	this->path2file += "chunks.dat";
	this->locTable = new int32_t[1024];
	this->bytes4096_2 = new int8_t[4096];
	memset(this->bytes4096_2, 0, 4096);
}
void RegionFile::close() {
	if(this->fileRaw) {
		fclose(this->fileRaw);
		this->fileRaw = 0;
	}
}
bool_t RegionFile::open() {
	this->close();
	this->stdMap.clear();
	memset(this->locTable, 0, 4096u);
	FILE* file = fopen(this->path2file.c_str(), "r+b");
	this->fileRaw = file;
	if(file) {
		fread(this->locTable, 4u, 1024u, file);
		fseek(file, 0, SEEK_END);
		long length = ftell(file);
		int32_t sectors = (int32_t)((length + 4095) / 4096);
		if(sectors < 1) sectors = 1;
		for(int32_t i = 0; i < 1024; ++i) {
			int32_t entry = this->locTable[i];
			if(entry) {
				int32_t end = (entry >> 8) + (entry & 0xFF);
				if(end > sectors) sectors = end;
			}
		}
		for(int32_t s = 0; s < sectors; ++s) {
			this->stdMap[s] = 1;
		}
		this->stdMap[0] = 0; //the table
		for(int32_t i = 0; i < 1024; ++i) {
			int32_t entry = this->locTable[i];
			if(entry) {
				for(int32_t k = 0; k < (entry & 0xFF); ++k) {
					this->stdMap[(entry >> 8) + k] = 0;
				}
			}
		}
	} else {
		file = fopen(this->path2file.c_str(), "w+b");
		this->fileRaw = file;
		if(!file) {
			return 0;
		}
		fwrite(this->locTable, 4u, 1024u, file);
		this->stdMap[0] = 0;
	}
	return this->fileRaw != 0;
}
bool_t RegionFile::readChunk(int32_t chunkX, int32_t chunkZ, RakNet::BitStream** a4) {
	if(chunkX < 0 || chunkX > 31 || chunkZ < 0 || chunkZ > 31) return 0;
	int32_t entry = this->locTable[32 * chunkZ + chunkX];
	if(entry) {
		fseek(this->fileRaw, (entry >> 8) << 12, SEEK_SET);
		int32_t n = 0;
		fread(&n, 4u, 1u, this->fileRaw);
		n -= 4;
		if(n <= 0 || n > 256 * 4096) return 0;
		uint8_t* v8 = new uint8_t[n];
		fread(v8, 1u, n, this->fileRaw);
		*a4 = new RakNet::BitStream(v8, n, 0);
		return 1;
	}
	return 0;
}
bool_t RegionFile::write(int32_t sector, RakNet::BitStream& a3) {
	fseek(this->fileRaw, sector << 12, SEEK_SET);
	int32_t v6 = a3.GetNumberOfBytesUsed() + 4;
	fwrite(&v6, 4u, 1u, this->fileRaw);
	fwrite(a3.GetData(), 1u, a3.GetNumberOfBytesUsed(), this->fileRaw);
	return 1;
}
bool_t RegionFile::writeChunk(int32_t chunkX, int32_t chunkZ, RakNet::BitStream& data) {
	if(chunkX < 0 || chunkX > 31 || chunkZ < 0 || chunkZ > 31) return 0;
	int32_t index = chunkX + 32 * chunkZ;
	int32_t sectorsNeeded = ((int32_t)(data.GetNumberOfBytesUsed() + 4) >> 12) + 1;
	if(sectorsNeeded > 256) return 0;

	int32_t entry = this->locTable[index];
	int32_t oldStart = entry >> 8;
	int32_t oldCount = entry & 0xFF;
	if(oldStart && oldCount == sectorsNeeded) { //same size: overwrite
		this->write(oldStart, data);
		fflush(this->fileRaw);
		return 1;
	}
	if(oldStart) { //the sectors it used are free now
		for(int32_t i = 0; i < oldCount; ++i) {
			this->stdMap[oldStart + i] = 1;
		}
	}

	//First run of free sectors that is big enough
	int32_t total = (int32_t)this->stdMap.size();
	int32_t runStart = -1, runLength = 0;
	for(int32_t s = 0; s < total; ++s) {
		if(this->stdMap[s]) {
			if(runLength == 0) runStart = s;
			if(++runLength == sectorsNeeded) break;
		} else {
			runLength = 0;
			runStart = -1;
		}
	}
	if(runLength < sectorsNeeded) { //Not enough: grow the file. The free sectors that are at its end are reused
		if(runLength == 0) runStart = total;
		fseek(this->fileRaw, 0, SEEK_END);
		long length = ftell(this->fileRaw);
		long pad = (4096 - (length % 4096)) % 4096;
		if(pad) fwrite(this->bytes4096_2, 1u, (size_t)pad, this->fileRaw);
		for(int32_t i = runLength; i < sectorsNeeded; ++i) {
			fwrite(this->bytes4096_2, 1u, 4096u, this->fileRaw);
			this->stdMap[runStart + i] = 1;
		}
	}
	for(int32_t i = 0; i < sectorsNeeded; ++i) {
		this->stdMap[runStart + i] = 0;
	}
	this->locTable[index] = sectorsNeeded | (runStart << 8);
	this->write(runStart, data);
	fseek(this->fileRaw, index * 4, SEEK_SET);
	fwrite(&this->locTable[index], 4u, 1u, this->fileRaw);
	fflush(this->fileRaw);
	return 1;
}

RegionFile::~RegionFile() {
	this->close();
	if(this->locTable) delete[] this->locTable;
	if(this->bytes4096_2) delete[] this->bytes4096_2;
}
