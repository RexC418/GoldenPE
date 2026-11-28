#include <GoldenPESettings.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool_t GoldenPESettings::steveEnabled = 1;
bool_t GoldenPESettings::steveButton = 1;
bool_t GoldenPESettings::naturalSteves = 0;
int32_t GoldenPESettings::steveCount = GoldenPESettings::MIN_STEVES;
int32_t GoldenPESettings::texturePack = 0;
int32_t GoldenPESettings::oakPlanksTexture = 0;
int32_t GoldenPESettings::grassBlockTexture = 0;
int32_t GoldenPESettings::cobblestoneTexture = 0;
int32_t GoldenPESettings::mossyCobblestoneTexture = 0;
std::string GoldenPESettings::path;

int32_t GoldenPESettings::clampSteveCount(int32_t count) {
	if(count < MIN_STEVES) return MIN_STEVES;
	if(count > MAX_STEVES) return MAX_STEVES;
	return count;
}
static int32_t zeroOrOne(int32_t v) {
	return v ? 1 : 0;
}
void GoldenPESettings::setFolderAndLoad(const std::string& folder) {
	GoldenPESettings::path = folder + "/goldenpe.txt";
	FILE* f = fopen(GoldenPESettings::path.c_str(), "r");
	if(!f) return;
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
		else if(!strcmp(line, "texture_pack")) texturePack = zeroOrOne(value);
		else if(!strcmp(line, "pre_oak_planks")) oakPlanksTexture = zeroOrOne(value);
		else if(!strcmp(line, "pre_grass_block")) grassBlockTexture = zeroOrOne(value);
		else if(!strcmp(line, "pre_cobblestone")) cobblestoneTexture = zeroOrOne(value);
		else if(!strcmp(line, "pre_mossy_cobblestone")) mossyCobblestoneTexture = zeroOrOne(value);
	}
	fclose(f);
}
void GoldenPESettings::save() {
	if(GoldenPESettings::path.empty()) return;
	FILE* f = fopen(GoldenPESettings::path.c_str(), "w");
	if(!f) return;
	fprintf(f, "steve_enabled:%d\n", (int)steveEnabled);
	fprintf(f, "steve_button:%d\n", (int)steveButton);
	fprintf(f, "natural_steves:%d\n", (int)naturalSteves);
	fprintf(f, "steve_count:%d\n", (int)steveCount);
	fprintf(f, "texture_pack:%d\n", (int)texturePack);
	fprintf(f, "pre_oak_planks:%d\n", (int)oakPlanksTexture);
	fprintf(f, "pre_grass_block:%d\n", (int)grassBlockTexture);
	fprintf(f, "pre_cobblestone:%d\n", (int)cobblestoneTexture);
	fprintf(f, "pre_mossy_cobblestone:%d\n", (int)mossyCobblestoneTexture);
	fclose(f);
}
