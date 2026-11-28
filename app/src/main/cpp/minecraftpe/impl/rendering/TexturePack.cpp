#include <rendering/TexturePack.hpp>
#include <GoldenPESettings.hpp>
#include <tile/GrassTile.hpp>
#include <tile/Tile.hpp>
#include <tile/WoodTile.hpp>

//The tiles of the Pre-Classic atlas (512 x 256, tiles of 16 x 16) that can be chosen: (column, row), both starting at 0.
//The first option of every block is the one of index 0 of its sub-button, the second one is the one of index 1.
static const int32_t OAK_PLANKS[2][2] = {{22, 0}, {5, 9}};          //RD-20090515 = row 1 block 23, RD-161348 = row 10 block 6
static const int32_t COBBLESTONE[2][2] = {{5, 0}, {4, 9}};          //RD-132211 = row 1 block 6, RD-20090515 = row 10 block 5
static const int32_t MOSSY_COBBLESTONE[2][2] = {{6, 0}, {5, 10}};   //RD-132211 = row 1 block 7, RD-20090515 = row 11 block 6
//Grass Block of RD-132211: one texture for every face. The snow one is used on every face only when there is snow above it.
static const int32_t GRASS_BLOCK_RD132211[2] = {0, 0};              //row 1 block 1
static const int32_t GRASS_BLOCK_SNOW[2] = {4, 10};                 //row 11 block 5

static bool_t originalsSaved = 0;
static TextureUVCoordinateSet originalCobblestone, originalOak, originalMossy, originalGrass[5];

//WoodTile::getTexture() returns field_80.getUV(data), and getUV(0) returns uvCoords, not uv[0]. Planks (data 0) read uvCoords,
//so that is the one that has to change. uv[0] is kept equal to it.
static void setWoodUV(WoodTile* wood, const TextureUVCoordinateSet& uv) {
	wood->field_80.uvCoords = uv;
	if(!wood->field_80.uv.empty()) wood->field_80.uv[0] = uv;
}

static TextureUVCoordinateSet tileUV(const int32_t* position, const TextureUVCoordinateSet& like) {
	float w = like.width > 0.0f ? like.width : 512.0f;
	float h = like.height > 0.0f ? like.height : 256.0f;
	float x = (float)(position[0] * 16);
	float y = (float)(position[1] * 16);
	return TextureUVCoordinateSet(x / w, y / h, (x + 16.0f) / w, (y + 16.0f) / h, w, h);
}

const char* TexturePack::getTerrainAtlasName() {
	if(GoldenPESettings::texturePack == 1) return "goldenpe/textures/preclassic/terrain-atlas.tga";
	return "terrain-atlas.tga";
}
void TexturePack::apply() {
	if(!Tile::grass || !Tile::stoneBrick || !Tile::wood || !Tile::mossStone) return; //the tiles are not created yet
	GrassTile* grass = (GrassTile*)Tile::grass;
	WoodTile* wood = (WoodTile*)Tile::wood;
	if(wood->field_80.uv.empty()) return;

	if(!originalsSaved) {
		originalsSaved = 1;
		originalCobblestone = Tile::stoneBrick->textureUV;
		originalMossy = Tile::mossStone->textureUV;
		originalOak = wood->field_80.uvCoords;
		originalGrass[0] = grass->field_80;
		originalGrass[1] = grass->field_98;
		originalGrass[2] = grass->field_B0;
		originalGrass[3] = grass->field_C8;
		originalGrass[4] = grass->field_E0;
	}
	//Start from the original ones
	Tile::stoneBrick->textureUV = originalCobblestone;
	Tile::mossStone->textureUV = originalMossy;
	setWoodUV(wood, originalOak);
	grass->field_80 = originalGrass[0];
	grass->field_98 = originalGrass[1];
	grass->field_B0 = originalGrass[2];
	grass->field_C8 = originalGrass[3];
	grass->field_E0 = originalGrass[4];
	if(GoldenPESettings::texturePack != 1) return;

	setWoodUV(wood, tileUV(OAK_PLANKS[GoldenPESettings::oakPlanksTexture ? 1 : 0], originalOak));
	Tile::stoneBrick->textureUV = tileUV(COBBLESTONE[GoldenPESettings::cobblestoneTexture ? 1 : 0], originalCobblestone);
	Tile::mossStone->textureUV = tileUV(MOSSY_COBBLESTONE[GoldenPESettings::mossyCobblestoneTexture ? 1 : 0], originalMossy);
	if(!GoldenPESettings::grassBlockTexture) {
		//rd-132211: GrassTile::getTexture(level, ...) picks field_C8 (snow) or field_80 (no snow) for every face
		TextureUVCoordinateSet uv = tileUV(GRASS_BLOCK_RD132211, originalGrass[1]);
		grass->field_80 = uv;
		grass->field_98 = uv;
		grass->field_B0 = uv;
		grass->field_C8 = tileUV(GRASS_BLOCK_SNOW, originalGrass[1]);
		grass->field_E0 = uv;
	}
}
