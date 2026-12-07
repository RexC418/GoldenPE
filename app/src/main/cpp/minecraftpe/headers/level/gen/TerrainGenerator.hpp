#pragma once
#include <_types.h>

//Terrain generators a world can use.
//The generator of a world is saved in its level.dat as the int tag "TerrainGenerator".
enum TerrainGeneratorType {
	//Original MCPE 0.8.1 generator (RandomLevelSource).
	//It is also the one used by worlds saved before the Terrain Generation setting existed (they have no tag).
	TERRAIN_GENERATOR_MCPE_081 = 0,
	//Minecraft Pre-Classic rd-132211
	TERRAIN_GENERATOR_RD_132211 = 1,
	//Minecraft Pre-Classic rd-161348
	TERRAIN_GENERATOR_RD_161348 = 2,
	//Minecraft Classic 0.0.3a (Classic003ALevelSource: LevelGen.java and NoiseMap.java)
	TERRAIN_GENERATOR_CLASSIC_003A = 3,
	//Minecraft Classic 0.0.12a (Classic0012ALevelSource: Level.generateLevel() and NoiseMap.java of that version)
	TERRAIN_GENERATOR_CLASSIC_0012A = 4,
	//Minecraft Classic 0.0.13a (Classic0013ALevelSource: LevelGen.generateLevel() of that version). It has a size option, see TerrainSize
	TERRAIN_GENERATOR_CLASSIC_0013A = 5,
	//Minecraft Classic 0.0.13a_03 (Classic0013A03LevelSource: LevelGen.generateLevel() and its Perlin noise of that version). Fixed 256 x 256 x 64
	TERRAIN_GENERATOR_CLASSIC_0013A03 = 6,
	//Minecraft Classic 0.0.14a_08 (Classic0014A08LevelSource: LevelGen.generateLevel() of that version, with its trees). It has a size option, see TerrainSize
	TERRAIN_GENERATOR_CLASSIC_0014A08 = 7,
	//Minecraft Classic 0.0.15a (Classic0015ALevelSource: LevelGen.generateLevel() of that version, with its own trees). It has a size option, see TerrainSize
	TERRAIN_GENERATOR_CLASSIC_0015A = 8,
	//Minecraft Classic 0.0.19a (Classic0019ALevelSource: LevelGen.generateLevel() of that version, with its caves, its noise and its own trees).
	//It has a size option, see TerrainSize
	TERRAIN_GENERATOR_CLASSIC_0019A = 9,
	//Minecraft Classic 0.24 Survival Test (Classic0024LevelSource: LevelGen.generateLevel() of that version, with its noise, its caves,
	//its trees, its flowers and its mushrooms). It has a size option, see TerrainSize
	TERRAIN_GENERATOR_CLASSIC_0024 = 10
};

//Sizes of the worlds of the generators that have a size option: Classic 0.0.13a, Classic 0.0.14a_08, Classic 0.0.15a, Classic 0.0.19a and
//Classic 0.24 Survival Test. The size is saved in
//level.dat as the int tag "TerrainSize", next to the generator. Each generator only has some of these sizes, see getSizeOption().
enum TerrainSize {
	//Minecraft.java's generateLevel(256, 256, 64): 256 x 256 blocks of ground and 64 high. Classic 0.0.14a_08's Normal
	TERRAIN_SIZE_DEFAULT = 0,
	//Minecraft.generateNewLevel()'s generateLevel(32, 512, 64): 32 x 512 blocks of ground and 64 high (Classic 0.0.13a)
	TERRAIN_SIZE_LONG = 1,
	//Classic 0.0.14a_08's Small: Minecraft.generateLevel(name, 128, 128, 64): 128 x 128 blocks of ground and 64 high
	TERRAIN_SIZE_SMALL = 2,
	//Classic 0.0.14a_08's Huge: Minecraft.generateLevel(name, 512, 512, 64): 512 x 512 blocks of ground and 64 high
	TERRAIN_SIZE_HUGE = 3
};

//Values of the worlds of rd-132211 and rd-161348 (RubyDung.java creates both with "new Level(256, 256, 64)"), and of Classic 0.0.3a,
//Classic 0.0.12a and Classic 0.0.13a in its default size (Minecraft.java creates them the same way)
struct RD132211 {
	enum {
		WIDTH = 256,				//Level.width  (X axis)
		LENGTH = 256,				//Level.height (Z axis)
		DEPTH = 64,					//Level.depth  (Y axis): blocks only exist, and can only be placed, from y = 0 to y = 63
		TOP_LAYER = DEPTH * 2 / 3	//The Level constructor fills every block with y <= depth * 2 / 3 (y = 42). The last layer is the grass one.
	};
};
typedef RD132211 RubyDungWorld; //same size in both versions

//The long world of Classic 0.0.13a (TERRAIN_SIZE_LONG): Minecraft.generateNewLevel() calls generateLevel(32, 512, 64)
struct Classic0013ALongWorld {
	enum {
		WIDTH = 32,					//X axis
		LENGTH = 512,				//Z axis
		DEPTH = 64					//Y axis
	};
};

//The squares of Classic 0.0.14a_08: Minecraft.java's generateLevel(name, 128 << n, 128 << n, 64) for Small (n = 0), Normal
//(n = 1) and Huge (n = 2). The X and the Z axes have the same size, and Y is 64 as in RD132211::DEPTH.
struct Classic0014A08Worlds {
	enum {
		SMALL_SIDE = 128,	//TERRAIN_SIZE_SMALL
		NORMAL_SIDE = 256,	//TERRAIN_SIZE_DEFAULT
		HUGE_SIDE = 512		//TERRAIN_SIZE_HUGE
	};
};

//The squares of Classic 0.0.15a: Minecraft.java's generateLevel(name, 128 << n, 128 << n, 64) for Small (n = 0), Normal
//(n = 1) and Huge (n = 2), the buttons of its Generate new level screen. The X and the Z axes have the same size, and Y is 64.
struct Classic0015AWorlds {
	enum {
		SMALL_SIDE = 128,	//TERRAIN_SIZE_SMALL
		NORMAL_SIDE = 256,	//TERRAIN_SIZE_DEFAULT
		HUGE_SIDE = 512		//TERRAIN_SIZE_HUGE
	};
};

//The squares of Classic 0.0.19a: the same as Classic 0.0.15a. Minecraft.java's generateLevel(name, 128 << n, 128 << n, 64) for
//Small (n = 0), Normal (n = 1) and Huge (n = 2), the buttons of its Generate new level screen (NewLevelScreen). Y is 64.
struct Classic0019AWorlds {
	enum {
		SMALL_SIDE = 128,	//TERRAIN_SIZE_SMALL
		NORMAL_SIDE = 256,	//TERRAIN_SIZE_DEFAULT
		HUGE_SIDE = 512		//TERRAIN_SIZE_HUGE
	};
};

//The squares of Classic 0.24 Survival Test: the same as Classic 0.0.19a. Minecraft.java's generateLevel(name, 128 << n, 128 << n, 64)
//for Small (n = 0), Normal (n = 1) and Huge (n = 2), the buttons of its Generate new level screen. Y is 64 (Classic0024LevelGen::DEPTH).
struct Classic0024Worlds {
	enum {
		SMALL_SIDE = 128,	//TERRAIN_SIZE_SMALL
		NORMAL_SIDE = 256,	//TERRAIN_SIZE_DEFAULT
		HUGE_SIDE = 512		//TERRAIN_SIZE_HUGE
	};
};

struct TerrainGenerator {
	//Position, in the list of selectable generators, that is selected when nothing else was chosen (the original one)
	static const int32_t DEFAULT_SELECTION = 0;

	//Generators that can be picked in Terrain Settings -> Terrain Generation, in the order the arrow buttons go through them
	static int32_t getSelectableCount();
	static int32_t getSelectableType(int32_t index);

	//Generator picked in the Terrain Settings screen for the next world that gets created
	static int32_t getSelectedIndex();
	static void setSelectedIndex(int32_t index);
	static int32_t getSelectedType();

	//Size picked with the size sub-button of the Terrain Settings screen for the next world that gets created (a TerrainSize).
	//It is normalized to a size of the selected generator, and TERRAIN_SIZE_DEFAULT for the generators without a size option.
	static int32_t getSelectedSize();
	//Goes to the next size of the sub-button's list of the selected generator (Small, Normal, Huge), and to the first one after the last one
	static void cycleSelectedSize();
	//Size as the sub-button shows it, in the order of generateLevel(width, length, height): "128x128x64", "256x256x64",
	//"512x512x64" or "32x512x64"
	static const char* getSizeName(int32_t size);
	//true for the generators that have the size sub-button in Terrain Settings (Classic 0.0.13a, Classic 0.0.14a_08, Classic 0.0.15a,
	//Classic 0.0.19a and Classic 0.24 Survival Test)
	static bool_t hasSizeOption(int32_t type);
	//Number of sizes that the sub-button of a generator goes through, and the size at each position of that list
	static int32_t getSizeOptionCount(int32_t type);
	static int32_t getSizeOption(int32_t type, int32_t index);
	//The size that a world of this generator really has: TERRAIN_SIZE_DEFAULT when the generator has no size option, or when
	//the size is not one of the sizes of the generator
	static int32_t normalizeSize(int32_t type, int32_t size);

	//Name of the version the generator belongs to
	static const char* getVersionName(int32_t type);
	static bool_t isValid(int32_t type);
	//true for the generators of the RubyDung versions: 256 x 64 x 256 worlds with the void around them
	static bool_t isRubyDung(int32_t type);
	//true for the generators whose worlds have a fixed size: the ones of RubyDung, Classic 0.0.3a, Classic 0.0.12a, Classic 0.0.13a,
	//Classic 0.0.13a_03, Classic 0.0.14a_08, Classic 0.0.15a, Classic 0.0.19a and Classic 0.24 Survival Test
	static bool_t isFixedSize(int32_t type);
	//true if outside of the world there is the void (no Invisible Bedrock walls) instead of the original world limits.
	//Only RubyDung and Classic 0.0.3a have it. Classic 0.0.12a and later have the Invisible Bedrock walls of MCPE 0.8.1, see ChunkCache
	static bool_t hasVoidBorder(int32_t type);
	//true for the worlds of Classic 0.0.12a and later (fixed size, with Invisible Bedrock walls): outside of them LevelRenderer draws the
	//ground, the rock walls and the ocean of Classic, and the faces of the edges of the world are visible
	static bool_t hasClassicSurroundings(int32_t type);
	//Blocks can only exist and be placed below this height
	static int32_t getMaxBuildHeight(int32_t type);
	//Size of the world of a generator and of its size: X (width), Z (length) and Y (depth). The generators without a fixed size
	//get the size of RubyDung.
	static int32_t getWidth(int32_t type, int32_t size);
	static int32_t getLength(int32_t type, int32_t size);
	static int32_t getDepth(int32_t type, int32_t size);
};
