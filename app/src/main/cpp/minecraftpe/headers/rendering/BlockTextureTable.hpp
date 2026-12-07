#pragma once
#include <_types.h>

//The tiles of the terrain atlas, one TGA file per tile: assets/images/goldenpe/blocks/<base|mip0|mip1|mip2|mip3>/<file>/mcpe_0.8.1/<file>.tga
//The names of the entries are the ones of terrain.meta of MCPE 0.8.1, and so are the positions of the tiles in the atlas
//(512 x 256, tiles of 16 x 16). The tiles of an entry are its texture (the first one) and its additional textures (the others,
//getUV(1), getUV(2)...), and their files are "name", "name_1", "name_2"... (names ending in "_x" are "name0", "name1"...).
struct BlockTextureTile {
	const char* file;	//the name of the file, without the folder and the ".tga"
	int32_t col, row;	//the position of the tile in the atlas
};
struct BlockTextureEntry {
	const char* name;	//the name of the entry: TextureAtlas::getTextureItem(name)
	int32_t count;		//how many tiles: the texture and its additional textures
	BlockTextureTile tiles[16];
};

extern const BlockTextureEntry BLOCK_TEXTURE_TABLE[];
extern const int32_t BLOCK_TEXTURE_TABLE_SIZE;
