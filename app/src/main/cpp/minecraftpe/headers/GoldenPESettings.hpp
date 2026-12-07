#pragma once
#include <_types.h>
#include <rendering/TexturePack.hpp>
#include <string>

//Settings of the GoldenPE Features screen. They are saved in goldenpe.txt, next to options.txt.
struct GoldenPESettings {
	enum {
		MIN_STEVES = 10,
		MAX_STEVES = 100
	};
	//The Steve mob itself (the "Steves" button, part 0). When it is off no Steve exists: the saved ones are dropped.
	static bool_t steveEnabled;
	//The button of the player screen that spawns a Steve (part 2)
	static bool_t steveButton;
	//Steves spawn when a world is entered until the maximum is reached (part 1)
	static bool_t naturalSteves;
	//The maximum of Steves of a world (MIN_STEVES to MAX_STEVES, part 3). It also limits the manual spawn.
	static int32_t steveCount;
	//Textures screen: the version of every block (TexturePack), 0 = MCPE 0.8.1
	static int32_t textureVariant[TEXTURE_BLOCK_COUNT];

	static int32_t clampSteveCount(int32_t count);
	//Sets the folder of the settings file and reads it
	static void setFolderAndLoad(const std::string& folder);
	static void save();
private:
	static std::string path;
};
