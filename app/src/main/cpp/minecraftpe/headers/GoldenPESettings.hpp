#pragma once
#include <_types.h>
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
	//Textures: 0 = MCPE 0.8.1, 1 = Minecraft Pre-Classic
	static int32_t texturePack;
	//Only used with the Pre-Classic textures. Which version the texture of every block is from.
	static int32_t oakPlanksTexture;		//0 = RD-20090515, 1 = RD-161348
	static int32_t grassBlockTexture;		//0 = RD-132211,   1 = RD-20090515
	static int32_t cobblestoneTexture;		//0 = RD-132211,   1 = RD-20090515
	static int32_t mossyCobblestoneTexture;	//0 = RD-132211,   1 = RD-20090515

	static int32_t clampSteveCount(int32_t count);
	//Sets the folder of the settings file and reads it
	static void setFolderAndLoad(const std::string& folder);
	static void save();
private:
	static std::string path;
};
