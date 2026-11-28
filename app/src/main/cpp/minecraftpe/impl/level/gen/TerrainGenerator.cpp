#include <level/gen/TerrainGenerator.hpp>

//Generators shown in "Terrain Settings -> Terrain Generation", in the order the arrow buttons go through them.
//To add the generator of another version: add its id to TerrainGeneratorType, list it here, give it a name in
//getVersionName() and return its ChunkSource in Dimension::createRandomLevelSource().
static const int32_t selectableGenerators[] = {
	TERRAIN_GENERATOR_MCPE_081,
	TERRAIN_GENERATOR_RD_132211,
	TERRAIN_GENERATOR_RD_161348};

static int32_t selectedIndex = TerrainGenerator::DEFAULT_SELECTION;

int32_t TerrainGenerator::getSelectableCount() {
	return (int32_t)(sizeof(selectableGenerators) / sizeof(selectableGenerators[0]));
}
int32_t TerrainGenerator::getSelectableType(int32_t index) {
	if(index < 0 || index >= getSelectableCount()) index = DEFAULT_SELECTION;
	return selectableGenerators[index];
}
int32_t TerrainGenerator::getSelectedIndex() {
	return selectedIndex;
}
void TerrainGenerator::setSelectedIndex(int32_t index) {
	int32_t count = getSelectableCount();
	if(count <= 0) return;
	selectedIndex = ((index % count) + count) % count;
}
int32_t TerrainGenerator::getSelectedType() {
	return getSelectableType(selectedIndex);
}
const char* TerrainGenerator::getVersionName(int32_t type) {
	switch(type) {
		case TERRAIN_GENERATOR_RD_132211:
			return "RD-132211";
		case TERRAIN_GENERATOR_RD_161348:
			return "RD-161348";
		default:
			return "MCPE 0.8.1";
	}
}
bool_t TerrainGenerator::isValid(int32_t type) {
	return type == TERRAIN_GENERATOR_MCPE_081 || type == TERRAIN_GENERATOR_RD_132211 || type == TERRAIN_GENERATOR_RD_161348;
}
bool_t TerrainGenerator::isRubyDung(int32_t type) {
	return type == TERRAIN_GENERATOR_RD_132211 || type == TERRAIN_GENERATOR_RD_161348;
}
bool_t TerrainGenerator::hasVoidBorder(int32_t type) {
	return isRubyDung(type);
}
int32_t TerrainGenerator::getMaxBuildHeight(int32_t type) {
	if(isRubyDung(type)) return RD132211::DEPTH;
	return 128;
}
