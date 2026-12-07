#include <level/gen/TerrainGenerator.hpp>

//Generators shown in "Terrain Settings -> Terrain Generation", in the order the arrow buttons go through them.
//To add the generator of another version: add its id to TerrainGeneratorType, list it here, give it a name in
//getVersionName() and return its ChunkSource in Dimension::createRandomLevelSource().
static const int32_t selectableGenerators[] = {
	TERRAIN_GENERATOR_MCPE_081,
	TERRAIN_GENERATOR_RD_132211,
	TERRAIN_GENERATOR_RD_161348,
	TERRAIN_GENERATOR_CLASSIC_003A,
	TERRAIN_GENERATOR_CLASSIC_0012A,
	TERRAIN_GENERATOR_CLASSIC_0013A,
	TERRAIN_GENERATOR_CLASSIC_0013A03,
	TERRAIN_GENERATOR_CLASSIC_0014A08,
	TERRAIN_GENERATOR_CLASSIC_0015A,
	TERRAIN_GENERATOR_CLASSIC_0019A,
	TERRAIN_GENERATOR_CLASSIC_0024};

//The sizes of the size sub-button of each generator, in the order the sub-button goes through them
static const int32_t classic0013ASizes[] = {TERRAIN_SIZE_DEFAULT, TERRAIN_SIZE_LONG};
//Small, Normal and Huge, the order of the buttons of Minecraft Classic 0.0.14a_08's Generate new level screen
static const int32_t classic0014A08Sizes[] = {TERRAIN_SIZE_SMALL, TERRAIN_SIZE_DEFAULT, TERRAIN_SIZE_HUGE};
//Small, Normal and Huge, the order of the buttons of Minecraft Classic 0.0.15a's Generate new level screen (NewLevelScreen)
static const int32_t classic0015ASizes[] = {TERRAIN_SIZE_SMALL, TERRAIN_SIZE_DEFAULT, TERRAIN_SIZE_HUGE};
//Small, Normal and Huge, the order of the buttons of Minecraft Classic 0.0.19a's Generate new level screen (NewLevelScreen)
static const int32_t classic0019ASizes[] = {TERRAIN_SIZE_SMALL, TERRAIN_SIZE_DEFAULT, TERRAIN_SIZE_HUGE};
//Small, Normal and Huge, the order of the buttons of Minecraft Classic 0.24 Survival Test's Generate new level screen
static const int32_t classic0024Sizes[] = {TERRAIN_SIZE_SMALL, TERRAIN_SIZE_DEFAULT, TERRAIN_SIZE_HUGE};

static int32_t selectedIndex = TerrainGenerator::DEFAULT_SELECTION;
//Size picked with the size sub-button, see TerrainSize. It is only used by the generators that have a size option.
static int32_t selectedSize = TERRAIN_SIZE_DEFAULT;

//true for the long world of Classic 0.0.13a. normalizeSize() makes sure that only that generator can have it.
static bool_t isLongWorld(int32_t type, int32_t size) {
	return TerrainGenerator::normalizeSize(type, size) == TERRAIN_SIZE_LONG;
}

//Side of the squares of Classic 0.0.14a_08 (width and length), for a size that normalizeSize() accepted
static int32_t classic0014A08Side(int32_t size) {
	if(size == TERRAIN_SIZE_SMALL) return Classic0014A08Worlds::SMALL_SIDE;
	if(size == TERRAIN_SIZE_HUGE) return Classic0014A08Worlds::HUGE_SIDE;
	return Classic0014A08Worlds::NORMAL_SIDE;
}

//Side of the squares of Classic 0.0.15a (width and length), for a size that normalizeSize() accepted
static int32_t classic0015ASide(int32_t size) {
	if(size == TERRAIN_SIZE_SMALL) return Classic0015AWorlds::SMALL_SIDE;
	if(size == TERRAIN_SIZE_HUGE) return Classic0015AWorlds::HUGE_SIDE;
	return Classic0015AWorlds::NORMAL_SIDE;
}

//Side of the squares of Classic 0.0.19a (width and length), for a size that normalizeSize() accepted
static int32_t classic0019ASide(int32_t size) {
	if(size == TERRAIN_SIZE_SMALL) return Classic0019AWorlds::SMALL_SIDE;
	if(size == TERRAIN_SIZE_HUGE) return Classic0019AWorlds::HUGE_SIDE;
	return Classic0019AWorlds::NORMAL_SIDE;
}

//Side of the squares of Classic 0.24 Survival Test (width and length), for a size that normalizeSize() accepted
static int32_t classic0024Side(int32_t size) {
	if(size == TERRAIN_SIZE_SMALL) return Classic0024Worlds::SMALL_SIDE;
	if(size == TERRAIN_SIZE_HUGE) return Classic0024Worlds::HUGE_SIDE;
	return Classic0024Worlds::NORMAL_SIDE;
}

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
int32_t TerrainGenerator::getSelectedSize() {
	return normalizeSize(getSelectedType(), selectedSize);
}
void TerrainGenerator::cycleSelectedSize() {
	int32_t type = getSelectedType();
	int32_t count = getSizeOptionCount(type);
	if(count <= 0) return;
	//The position of the size that is shown now. A size that the generator does not have is shown as the first one.
	int32_t current = getSelectedSize();
	int32_t index = 0;
	for(int32_t i = 0; i < count; ++i) {
		if(getSizeOption(type, i) == current) index = i;
	}
	//The sub-button goes through the list of its sizes in the order of the list (Small, Normal, Huge): from Small it goes to Normal,
	//from Normal to Huge, and from Huge back to Small. The default size is Normal. A generator with two sizes has the same result in both directions.
	selectedSize = getSizeOption(type, (index + 1) % count);
}
const char* TerrainGenerator::getSizeName(int32_t size) {
	switch(size) {
		case TERRAIN_SIZE_LONG:
			return "Large";
		case TERRAIN_SIZE_SMALL:
			return "Small";
		case TERRAIN_SIZE_HUGE:
			return "Huge";
		default:
			return "Normal";
	}
}
int32_t TerrainGenerator::getSizeOptionCount(int32_t type) {
	switch(type) {
		case TERRAIN_GENERATOR_CLASSIC_0013A:
			return (int32_t)(sizeof(classic0013ASizes) / sizeof(classic0013ASizes[0]));
		case TERRAIN_GENERATOR_CLASSIC_0014A08:
			return (int32_t)(sizeof(classic0014A08Sizes) / sizeof(classic0014A08Sizes[0]));
		case TERRAIN_GENERATOR_CLASSIC_0015A:
			return (int32_t)(sizeof(classic0015ASizes) / sizeof(classic0015ASizes[0]));
		case TERRAIN_GENERATOR_CLASSIC_0019A:
			return (int32_t)(sizeof(classic0019ASizes) / sizeof(classic0019ASizes[0]));
		case TERRAIN_GENERATOR_CLASSIC_0024:
			return (int32_t)(sizeof(classic0024Sizes) / sizeof(classic0024Sizes[0]));
		default:
			return 0;
	}
}
int32_t TerrainGenerator::getSizeOption(int32_t type, int32_t index) {
	if(index < 0 || index >= getSizeOptionCount(type)) return TERRAIN_SIZE_DEFAULT;
	if(type == TERRAIN_GENERATOR_CLASSIC_0013A) return classic0013ASizes[index];
	if(type == TERRAIN_GENERATOR_CLASSIC_0015A) return classic0015ASizes[index];
	if(type == TERRAIN_GENERATOR_CLASSIC_0019A) return classic0019ASizes[index];
	if(type == TERRAIN_GENERATOR_CLASSIC_0024) return classic0024Sizes[index];
	return classic0014A08Sizes[index];
}
bool_t TerrainGenerator::hasSizeOption(int32_t type) {
	return getSizeOptionCount(type) > 0;
}
int32_t TerrainGenerator::normalizeSize(int32_t type, int32_t size) {
	int32_t count = getSizeOptionCount(type);
	for(int32_t i = 0; i < count; ++i) {
		if(getSizeOption(type, i) == size) return size;
	}
	return TERRAIN_SIZE_DEFAULT;
}
const char* TerrainGenerator::getVersionName(int32_t type) {
	switch(type) {
		case TERRAIN_GENERATOR_RD_132211:
			return "RD-132211";
		case TERRAIN_GENERATOR_RD_161348:
			return "RD-161348";
		case TERRAIN_GENERATOR_CLASSIC_003A:
			return "Classic 0.0.3a";
		case TERRAIN_GENERATOR_CLASSIC_0012A:
			return "Classic 0.0.12a";
		case TERRAIN_GENERATOR_CLASSIC_0013A:
			return "Classic 0.0.13a";
		case TERRAIN_GENERATOR_CLASSIC_0013A03:
			return "Classic 0.0.13a_03";
		case TERRAIN_GENERATOR_CLASSIC_0014A08:
			return "Classic 0.0.14a_08";
		case TERRAIN_GENERATOR_CLASSIC_0015A:
			return "Classic 0.0.15a";
		case TERRAIN_GENERATOR_CLASSIC_0019A:
			return "Classic 0.0.19a";
		case TERRAIN_GENERATOR_CLASSIC_0024:
			return "Classic 0.24 Survival Test";
		default:
			return "MCPE 0.8.1";
	}
}
bool_t TerrainGenerator::isValid(int32_t type) {
	return type == TERRAIN_GENERATOR_MCPE_081 || type == TERRAIN_GENERATOR_RD_132211 || type == TERRAIN_GENERATOR_RD_161348 ||
		type == TERRAIN_GENERATOR_CLASSIC_003A || type == TERRAIN_GENERATOR_CLASSIC_0012A || type == TERRAIN_GENERATOR_CLASSIC_0013A ||
		type == TERRAIN_GENERATOR_CLASSIC_0013A03 || type == TERRAIN_GENERATOR_CLASSIC_0014A08 || type == TERRAIN_GENERATOR_CLASSIC_0015A ||
		type == TERRAIN_GENERATOR_CLASSIC_0019A || type == TERRAIN_GENERATOR_CLASSIC_0024;
}
bool_t TerrainGenerator::isRubyDung(int32_t type) {
	return type == TERRAIN_GENERATOR_RD_132211 || type == TERRAIN_GENERATOR_RD_161348;
}
bool_t TerrainGenerator::isFixedSize(int32_t type) {
	return isRubyDung(type) || type == TERRAIN_GENERATOR_CLASSIC_003A || type == TERRAIN_GENERATOR_CLASSIC_0012A || type == TERRAIN_GENERATOR_CLASSIC_0013A ||
		type == TERRAIN_GENERATOR_CLASSIC_0013A03 || type == TERRAIN_GENERATOR_CLASSIC_0014A08 || type == TERRAIN_GENERATOR_CLASSIC_0015A ||
		type == TERRAIN_GENERATOR_CLASSIC_0019A || type == TERRAIN_GENERATOR_CLASSIC_0024;
}
bool_t TerrainGenerator::hasVoidBorder(int32_t type) {
	//RubyDung and Classic 0.0.3a have the void around their worlds. The other generators have the Invisible Bedrock walls
	return isRubyDung(type) || type == TERRAIN_GENERATOR_CLASSIC_003A;
}
bool_t TerrainGenerator::hasClassicSurroundings(int32_t type) {
	return isFixedSize(type) && !hasVoidBorder(type);
}
int32_t TerrainGenerator::getMaxBuildHeight(int32_t type) {
	if(isFixedSize(type)) return RD132211::DEPTH;
	return 128;
}
int32_t TerrainGenerator::getWidth(int32_t type, int32_t size) {
	if(isLongWorld(type, size)) return Classic0013ALongWorld::WIDTH;
	if(type == TERRAIN_GENERATOR_CLASSIC_0014A08) return classic0014A08Side(normalizeSize(type, size));
	if(type == TERRAIN_GENERATOR_CLASSIC_0015A) return classic0015ASide(normalizeSize(type, size));
	if(type == TERRAIN_GENERATOR_CLASSIC_0019A) return classic0019ASide(normalizeSize(type, size));
	if(type == TERRAIN_GENERATOR_CLASSIC_0024) return classic0024Side(normalizeSize(type, size));
	return RD132211::WIDTH;
}
int32_t TerrainGenerator::getLength(int32_t type, int32_t size) {
	if(isLongWorld(type, size)) return Classic0013ALongWorld::LENGTH;
	if(type == TERRAIN_GENERATOR_CLASSIC_0014A08) return classic0014A08Side(normalizeSize(type, size));
	if(type == TERRAIN_GENERATOR_CLASSIC_0015A) return classic0015ASide(normalizeSize(type, size));
	if(type == TERRAIN_GENERATOR_CLASSIC_0019A) return classic0019ASide(normalizeSize(type, size));
	if(type == TERRAIN_GENERATOR_CLASSIC_0024) return classic0024Side(normalizeSize(type, size));
	return RD132211::LENGTH;
}
int32_t TerrainGenerator::getDepth(int32_t type, int32_t size) {
	if(isLongWorld(type, size)) return Classic0013ALongWorld::DEPTH;
	return RD132211::DEPTH;
}
