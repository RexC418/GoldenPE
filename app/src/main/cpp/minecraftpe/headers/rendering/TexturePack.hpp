#pragma once
#include <_types.h>

struct AppPlatform;
struct TextureData;

//The blocks of the Textures screen (GoldenPE Features > Textures). Every one of them has its own version, saved in
//GoldenPESettings::textureVariant: 0 is always MCPE 0.8.1 (the original textures), the others are the versions of TexturePack.cpp.
enum TextureBlock {
	TEXTURE_BLOCK_OAK_PLANKS,
	TEXTURE_BLOCK_GRASS_BLOCK,
	TEXTURE_BLOCK_COBBLESTONE,
	TEXTURE_BLOCK_MOSSY_COBBLESTONE,
	TEXTURE_BLOCK_GRASS,
	TEXTURE_BLOCK_FERN,
	TEXTURE_BLOCK_OAK_SAPLING,
	TEXTURE_BLOCK_LAVA,
	TEXTURE_BLOCK_GOLD_ORE,
	TEXTURE_BLOCK_SAND,
	TEXTURE_BLOCK_GRAVEL,
	TEXTURE_BLOCK_OAK_WOOD,
	TEXTURE_BLOCK_OAK_LEAVES,
	TEXTURE_BLOCK_GLASS,
	TEXTURE_BLOCK_ROSE,
	TEXTURE_BLOCK_IRON_BLOCK,
	TEXTURE_BLOCK_GOLD_BLOCK,
	TEXTURE_BLOCK_TNT,
	TEXTURE_BLOCK_BRICKS,
	TEXTURE_BLOCK_COUNT
};

struct TexturePack {
	//The name of the block on the screen ("Oak Planks")
	static const char* blockName(int32_t block);
	//How many versions the block has, MCPE 0.8.1 included
	static int32_t variantCount(int32_t block);
	//The name of a version ("MCPE 0.8.1", "RD-132211"...)
	static const char* variantName(int32_t block, int32_t variant);
	//The version that is selected for the block, between 0 and variantCount - 1
	static int32_t selectedVariant(int32_t block);
	//The key of the block in goldenpe.txt ("texture_oak_planks")
	static const char* settingKey(int32_t block);
	//True when the selected version of the block is the one with that name ("Classic 0.26")
	static bool_t variantIs(int32_t block, const char* name);

	//The terrain atlas ("terrain-atlas.tga" of Textures) with its mipmaps: every tile is read from its own TGA file, the one of
	//the selected version when it has one and the one of MCPE 0.8.1 otherwise. The atlas is built from scratch every time.
	static TextureData buildTerrainAtlas(AppPlatform* platform, bool_t a4);
	//Sets the UVs that depend on the selected versions. Call it after changing them (before unloadTerrainAtlas).
	static void apply();
};
