#include <GoldenPESettings.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool_t GoldenPESettings::steveEnabled = 1;
bool_t GoldenPESettings::steveButton = 1;
bool_t GoldenPESettings::naturalSteves = 0;
int32_t GoldenPESettings::steveCount = GoldenPESettings::MIN_STEVES;
int32_t GoldenPESettings::textureVariant[TEXTURE_BLOCK_COUNT] = {0};
std::string GoldenPESettings::path;

int32_t GoldenPESettings::clampSteveCount(int32_t count) {
	if(count < MIN_STEVES) return MIN_STEVES;
	if(count > MAX_STEVES) return MAX_STEVES;
	return count;
}
static int32_t zeroOrOne(int32_t v) {
	return v ? 1 : 0;
}
//A version that does not exist for the block is the one of MCPE 0.8.1
static int32_t validVariant(int32_t block, int32_t v) {
	if(v < 0 || v >= TexturePack::variantCount(block)) return 0;
	return v;
}
void GoldenPESettings::setFolderAndLoad(const std::string& folder) {
	GoldenPESettings::path = folder + "/goldenpe.txt";
	FILE* f = fopen(GoldenPESettings::path.c_str(), "r");
	if(!f) return;
	//The Pre-Classic textures of the previous versions: "texture_pack:1" picked one version of each block with the keys below
	bool_t hasOldPack = 0;
	int32_t oldPack = 0, oldOakPlanks = 0, oldGrassBlock = 0, oldCobblestone = 0, oldMossyCobblestone = 0;
	char line[256];
	while(fgets(line, sizeof(line), f)) {
		char* colon = strchr(line, ':');
		if(!colon) continue;
		*colon = 0;
		int32_t value = atoi(colon + 1);
		if(!strcmp(line, "steve_enabled")) steveEnabled = zeroOrOne(value);
		else if(!strcmp(line, "steve_button")) steveButton = zeroOrOne(value);
		else if(!strcmp(line, "natural_steves")) naturalSteves = zeroOrOne(value);
		else if(!strcmp(line, "steve_count")) steveCount = clampSteveCount(value);
		else if(!strncmp(line, "texture_", 8) && strcmp(line, "texture_pack")) {
			//One key per block (TexturePack::settingKey): the version of the block, 0 = MCPE 0.8.1
			for(int32_t block = 0; block < TEXTURE_BLOCK_COUNT; ++block) {
				if(!strcmp(line, TexturePack::settingKey(block))) {
					textureVariant[block] = validVariant(block, value);
					break;
				}
			}
		}
		else if(!strcmp(line, "texture_pack")) { hasOldPack = 1; oldPack = zeroOrOne(value); }
		else if(!strcmp(line, "pre_oak_planks")) oldOakPlanks = zeroOrOne(value);
		else if(!strcmp(line, "pre_grass_block")) oldGrassBlock = zeroOrOne(value);
		else if(!strcmp(line, "pre_cobblestone")) oldCobblestone = zeroOrOne(value);
		else if(!strcmp(line, "pre_mossy_cobblestone")) oldMossyCobblestone = zeroOrOne(value);
	}
	fclose(f);
	//The old pack is converted once: its versions are the ones of the new list (MCPE 0.8.1 first), and save() drops the old keys.
	if(hasOldPack && oldPack == 1) {
		textureVariant[TEXTURE_BLOCK_OAK_PLANKS] = oldOakPlanks ? 2 : 1;		//RD-161348 or RD-20090515
		textureVariant[TEXTURE_BLOCK_GRASS_BLOCK] = oldGrassBlock ? 2 : 1;		//RD-20090515 or RD-132211
		textureVariant[TEXTURE_BLOCK_COBBLESTONE] = oldCobblestone ? 2 : 1;		//RD-20090515 or RD-132211
		textureVariant[TEXTURE_BLOCK_MOSSY_COBBLESTONE] = oldMossyCobblestone ? 2 : 1;
	}
}
void GoldenPESettings::save() {
	if(GoldenPESettings::path.empty()) return;
	FILE* f = fopen(GoldenPESettings::path.c_str(), "w");
	if(!f) return;
	fprintf(f, "steve_enabled:%d\n", (int)steveEnabled);
	fprintf(f, "steve_button:%d\n", (int)steveButton);
	fprintf(f, "natural_steves:%d\n", (int)naturalSteves);
	fprintf(f, "steve_count:%d\n", (int)steveCount);
	for(int32_t block = 0; block < TEXTURE_BLOCK_COUNT; ++block) {
		fprintf(f, "%s:%d\n", TexturePack::settingKey(block), (int)textureVariant[block]);
	}
	fclose(f);
}
