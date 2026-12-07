#include <rendering/TexturePack.hpp>
#include <AppPlatform.hpp>
#include <GoldenPESettings.hpp>
#include <rendering/BlockTextureTable.hpp>
#include <rendering/TextureAtlasTextureItem.hpp>
#include <rendering/textures/TextureData.hpp>
#include <tile/GrassTile.hpp>
#include <tile/Tile.hpp>
#include <stdlib.h>
#include <string.h>
#include <string>

//The version of MCPE 0.8.1 is the folder of the tiles that have no other version selected
static const char* DEFAULT_VERSION = "mcpe_0.8.1";
//The terrain atlas: 512 x 256 with tiles of 16 x 16, and four mipmaps (the first one is 256 x 128 with tiles of 8 x 8)
static const int32_t ATLAS_WIDTH = 512;
static const int32_t ATLAS_HEIGHT = 256;
static const int32_t ATLAS_TILE = 16;
static const int32_t ATLAS_LEVELS = 5;
//The position of the tiles in the atlas is the one of the table, so the textures of MCPE 0.8.1 are the same as before
static const float ATLAS_INSET = 0.002f;

//A tile of a version: the tile file of the atlas slot `slot` is read from goldenpe/blocks/<level>/<file>/<folder>/<file>.tga.
//For example grass_1 with RD-132211 reads grass/rd-132211/grass.tga: the file of the version is the one of the block it belongs to.
struct TileFile {
	const char* slot;
	const char* folder;
	const char* file;
};
//The tiles that a version replaces. The list ends with a null slot.
struct TextureVariant {
	const char* name;
	TileFile files[4];
};
struct TextureBlockDef {
	const char* name;
	const char* key;			//the key of goldenpe.txt
	int32_t variantCount;
	TextureVariant variants[4];
};

//The versions of every block, in the order of the button: MCPE 0.8.1 first. Their files are in
//assets/images/goldenpe/blocks/<level>/<name>/<version>/<name>.tga, the same names as the terrain.meta tiles.
static const TextureBlockDef BLOCKS[TEXTURE_BLOCK_COUNT] = {
	{"Oak Planks", "texture_oak_planks", 4, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"RD-20090515", {{"planks", "rd-20090515", "planks"}, {0, 0, 0}}},
		{"RD-161348", {{"planks", "rd-161348", "planks"}, {0, 0, 0}}},
		{"Classic 0.0.14a", {{"planks", "classic_0.0.14a", "planks"}, {0, 0, 0}}}}},
	//RD-132211: one texture on every face, grass_1 and grass_3 included. The snow one (grass_2) is used when there is snow above.
	{"Grass Block", "texture_grass_block", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"RD-132211", {{"grass", "rd-132211", "grass"}, {"grass_1", "rd-132211", "grass"}, {"grass_2", "rd-132211", "grass_2"}, {"grass_3", "rd-132211", "grass_3"}}},
		{"RD-20090515", {{"grass", "rd-20090515", "grass"}, {"grass_3", "rd-20090515", "grass_3"}, {0, 0, 0}}}}},
	{"Cobblestone", "texture_cobblestone", 4, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"RD-132211", {{"cobblestone", "rd-132211", "cobblestone"}, {0, 0, 0}}},
		{"RD-20090515", {{"cobblestone", "rd-20090515", "cobblestone"}, {0, 0, 0}}},
		{"Classic 0.0.14a", {{"cobblestone", "classic_0.0.14a", "cobblestone"}, {0, 0, 0}}}}},
	{"Mossy Cobblestone", "texture_mossy_cobblestone", 4, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"RD-132211", {{"cobblestone_mossy", "rd-132211", "cobblestone_mossy"}, {0, 0, 0}}},
		{"RD-20090515", {{"cobblestone_mossy", "rd-20090515", "cobblestone_mossy"}, {0, 0, 0}}},
		{"Classic 0.26", {{"cobblestone_mossy", "classic_0.26", "cobblestone_mossy"}, {0, 0, 0}}}}},
	//Grass: tallgrass is the block render and tallgrass_3 the item one (TallGrass::getCarriedTexture)
	{"Grass", "texture_grass", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"RD-132211", {{"tallgrass", "rd-132211", "tallgrass"}, {"tallgrass_3", "rd-132211", "tallgrass_3"}, {0, 0, 0}}},
		{"RD-20090515", {{"tallgrass", "rd-20090515", "tallgrass"}, {"tallgrass_3", "rd-20090515", "tallgrass_3"}, {0, 0, 0}}}}},
	//Fern: tallgrass_2 is the block render and tallgrass_4 the item one
	{"Fern", "texture_fern", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"RD-132211", {{"tallgrass_2", "rd-132211", "tallgrass_2"}, {"tallgrass_4", "rd-132211", "tallgrass_4"}, {0, 0, 0}}},
		{"RD-20090515", {{"tallgrass_2", "rd-20090515", "tallgrass_2"}, {"tallgrass_4", "rd-20090515", "tallgrass_4"}, {0, 0, 0}}}}},
	//Oak Sapling: the sapling of data 0 is the main tile of "sapling" (Sapling::Sapling, getUV(0)); the others are spruce, birch and jungle
	{"Oak Sapling", "texture_oak_sapling", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"RD-161348", {{"sapling", "rd-161348", "sapling"}, {0, 0, 0}}},
		{"Classic 0.0.13a", {{"sapling", "classic_0.0.13a", "sapling"}, {0, 0, 0}}}}},
	//Lava: still_lava is the still one and flowing_lava the flowing one. Both are animated (LavaTexture, LavaSideTexture): with the
	//Classic version the animation has the colors and the transparency of these two textures (see LavaPalette.hpp).
	{"Lava", "texture_lava", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.12a", {{"still_lava", "classic_0.0.12a", "still_lava"}, {"flowing_lava", "classic_0.0.12a", "flowing_lava"}, {0, 0, 0}}}}},
	{"Gold Ore", "texture_gold_ore", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.14a", {{"gold_ore", "classic_0.0.14a", "gold_ore"}, {0, 0, 0}}}}},
	{"Sand", "texture_sand", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.14a", {{"sand", "classic_0.0.14a", "sand"}, {0, 0, 0}}}}},
	{"Gravel", "texture_gravel", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.14a", {{"gravel", "classic_0.0.14a", "gravel"}, {0, 0, 0}}},
		{"Classic 0.0.15a", {{"gravel", "classic_0.0.15a", "gravel"}, {0, 0, 0}}}}},
	//Oak Wood: "log" is the side of the oak log and "log_1" its top and bottom (TreeTile, getUV(0) and getUV(1))
	{"Oak Wood", "texture_oak_wood", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.14a", {{"log", "classic_0.0.14a", "log"}, {"log_1", "classic_0.0.14a", "log_1"}, {0, 0, 0}}}}},
	//Oak Leaves: leaves_opaque is the block with the fast graphics, leaves the one with the fancy graphics and leaves_4 the item
	//(LeafTile). Only the oak leaves (data 0) change: spruce, birch and jungle keep their tiles.
	{"Oak Leaves", "texture_oak_leaves", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.14a", {{"leaves", "classic_0.0.14a", "leaves"}, {"leaves_4", "classic_0.0.14a", "leaves_4"}, {"leaves_opaque", "classic_0.0.14a", "leaves_opaque"}, {0, 0, 0}}},
		{"Classic 0.0.15a", {{"leaves", "classic_0.0.15a", "leaves"}, {"leaves_4", "classic_0.0.15a", "leaves_4"}, {"leaves_opaque", "classic_0.0.15a", "leaves_opaque"}, {0, 0, 0}}}}},
	{"Glass", "texture_glass", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.19a", {{"glass", "classic_0.0.19a", "glass"}, {0, 0, 0}}},
		{"Classic 0.0.19a_01", {{"glass", "classic_0.0.19a_01", "glass"}, {0, 0, 0}}}}},
	//Rose: the tile of the rose of MCPE 0.8.1 is called flower_rose_blue
	{"Rose", "texture_rose", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.20a", {{"flower_rose_blue", "classic_0.0.20a", "flower_rose_blue"}, {0, 0, 0}}}}},
	//Block of Iron / Block of Gold with Classic 0.26: three textures, the sides (iron_block), the top (_1) and the bottom (_2). MetalTile
	//picks them by face. The tiles _1 and _2 only exist in the atlas for this version (see BlockTextureTable.cpp).
	{"Block of Iron", "texture_block_of_iron", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.26", {{"iron_block", "classic_0.26", "iron_block"}, {"iron_block_1", "classic_0.26", "iron_block_1"}, {"iron_block_2", "classic_0.26", "iron_block_2"}, {0, 0, 0}}}}},
	//Classic 0.0.20a has one texture on every face, only Classic 0.26 has the three of them
	{"Block of Gold", "texture_block_of_gold", 3, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.0.20a", {{"gold_block", "classic_0.0.20a", "gold_block"}, {0, 0, 0}}},
		{"Classic 0.26", {{"gold_block", "classic_0.26", "gold_block"}, {"gold_block_1", "classic_0.26", "gold_block_1"}, {"gold_block_2", "classic_0.26", "gold_block_2"}, {0, 0, 0}}}}},
	//TNT: "tnt" is the side tile. The top (tnt_1) and the bottom (tnt_2) stay the ones of MCPE 0.8.1.
	{"TNT", "texture_tnt", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.26", {{"tnt", "classic_0.26", "tnt"}, {0, 0, 0}}}}},
	{"Bricks", "texture_bricks", 2, {
		{"MCPE 0.8.1", {{0, 0, 0}}},
		{"Classic 0.26", {{"brick", "classic_0.26", "brick"}, {0, 0, 0}}}}},
};

//The index of RD-132211 in the versions of the Grass Block (see BLOCKS)
static const int32_t GRASS_BLOCK_RD132211 = 1;

const char* TexturePack::blockName(int32_t block) {
	return BLOCKS[block].name;
}
int32_t TexturePack::variantCount(int32_t block) {
	return BLOCKS[block].variantCount;
}
const char* TexturePack::variantName(int32_t block, int32_t variant) {
	return BLOCKS[block].variants[variant].name;
}
int32_t TexturePack::selectedVariant(int32_t block) {
	int32_t variant = GoldenPESettings::textureVariant[block];
	if(variant < 0 || variant >= BLOCKS[block].variantCount) return 0;
	return variant;
}
const char* TexturePack::settingKey(int32_t block) {
	return BLOCKS[block].key;
}
bool_t TexturePack::variantIs(int32_t block, const char* name) {
	return !strcmp(BLOCKS[block].variants[TexturePack::selectedVariant(block)].name, name);
}

//The file of a tile of the selected versions, or 0 when the tile is the one of MCPE 0.8.1
static const TileFile* selectedTileFile(const char* slot) {
	for(int32_t block = 0; block < TEXTURE_BLOCK_COUNT; ++block) {
		const TextureVariant& variant = BLOCKS[block].variants[TexturePack::selectedVariant(block)];
		for(int32_t i = 0; i < 4 && variant.files[i].slot; ++i) {
			if(!strcmp(variant.files[i].slot, slot)) return &variant.files[i];
		}
	}
	return 0;
}

//The folder of a mipmap level: base for the tiles of 16 x 16, mip0 for 8 x 8 (level 1 of the atlas), and so on
static std::string levelFolder(int32_t level) {
	if(level == 0) return "base";
	return "mip" + std::to_string(level - 1);
}
//Reads the tile file of a level. The image has to be 4 channels (32 bits) and the size of the tile; it is freed by the caller.
static bool_t loadTile(AppPlatform* platform, int32_t level, const std::string& file, const std::string& folder, bool_t a4, int32_t tileSize, ImageData& image) {
	std::string path = "goldenpe/blocks/" + levelFolder(level) + "/" + file + "/" + folder + "/" + file + ".tga";
	image = ImageData();
	platform->loadImage(image, path, a4);
	if(!image.pixels) return 0;
	if(image.field_C != 0 || image.width != tileSize || image.height != tileSize) {
		free(image.pixels);
		image = ImageData();
		return 0;
	}
	return 1;
}

TextureData TexturePack::buildTerrainAtlas(AppPlatform* platform, bool_t a4) {
	TextureData data;
	//The mipmaps are only built when GL can cap their levels with GL_TEXTURE_MAX_LEVEL, the same condition as AppPlatform::loadTexture.
	//Without it the chain is incomplete (it has to go down to 1 x 1 and stops at level 4), so the atlas is not drawn. On Android
	//TEXTURE_MAX_LEVEL is always 0: AppPlatform reads the extensions while it is constructed, before there is a GL context.
	const int32_t levels = AppPlatform::TEXTURE_MAX_LEVEL ? ATLAS_LEVELS : 1;
	for(int32_t level = 0; level < levels; ++level) {
		int32_t width = ATLAS_WIDTH >> level;
		int32_t height = ATLAS_HEIGHT >> level;
		int32_t tileSize = ATLAS_TILE >> level;
		uint8_t* pixels = (uint8_t*)calloc((size_t)width * height * 4, 1);
		if(!pixels) break;

		for(int32_t e = 0; e < BLOCK_TEXTURE_TABLE_SIZE; ++e) {
			const BlockTextureEntry& entry = BLOCK_TEXTURE_TABLE[e];
			for(int32_t t = 0; t < entry.count; ++t) {
				const BlockTextureTile& slot = entry.tiles[t];
				ImageData image;
				bool_t loaded = 0;
				const TileFile* chosen = selectedTileFile(slot.file);
				if(chosen) loaded = loadTile(platform, level, chosen->file, chosen->folder, a4, tileSize, image);
				//Without a file of the version (or when it is broken) the tile is the one of MCPE 0.8.1
				if(!loaded) loaded = loadTile(platform, level, slot.file, DEFAULT_VERSION, a4, tileSize, image);
				if(!loaded) continue;

				for(int32_t y = 0; y < tileSize; ++y) {
					memcpy(pixels + ((size_t)(slot.row * tileSize + y) * width + (size_t)slot.col * tileSize) * 4,
						image.pixels + (size_t)y * tileSize * 4, (size_t)tileSize * 4);
				}
				free(image.pixels);
			}
		}

		ImageData atlas;
		atlas.width = width;
		atlas.height = height;
		atlas.pixels = pixels;
		atlas.field_C = 0;
		atlas.lod = level;
		if(level == 0) data.image = atlas;
		else data.images.push_back(atlas);
	}
	data.field_18 = 0;
	return data;
}

void TexturePack::apply() {
	if(!Tile::grass) return;
	GrassTile* grass = (GrassTile*)Tile::grass;
	//The bottom of the grass block is dirt, except with RD-132211: there it is the grass texture on every face
	if(TexturePack::selectedVariant(TEXTURE_BLOCK_GRASS_BLOCK) == GRASS_BLOCK_RD132211) {
		grass->field_80 = *grass->getTextureItem("grass")->getUV(0);
	} else {
		grass->field_80 = grass->getTextureUVCoordinateSet("dirt", 0);
	}
}
