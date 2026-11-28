#pragma once
#include <_types.h>

//Texture packs of the GoldenPE Features screen: "MCPE 0.8.1 Textures" (the original ones) and "Minecraft Pre-Classic Textures".
//The Pre-Classic pack uses its own atlas, assets/images/goldenpe/textures/preclassic/terrain-atlas*.tga, which has the same
//layout as the one of MCPE 0.8.1 and has the textures of the Pre-Classic versions.
struct TexturePack {
	//Atlas of the blocks that has to be loaded
	static const char* getTerrainAtlasName();
	//Sets the textures of Oak Planks, Cobblestone, Mossy Cobblestone and Grass Block for the selected pack and their sub-buttons
	static void apply();
};
