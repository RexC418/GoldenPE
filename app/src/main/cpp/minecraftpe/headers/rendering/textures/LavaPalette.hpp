#pragma once
#include <_types.h>
#include <rendering/TexturePack.hpp>

//The animated lava with the Classic 0.0.12a version of the Lava block (Textures screen).
//The lava of MCPE 0.8.1 is animated with a heat between 0 and 1 for each pixel (LavaTexture and LavaSideTexture), which becomes a smooth
//color that is always opaque. The textures still_lava.tga and flowing_lava.tga of Classic 0.0.12a (they are the same image) have only five
//colors, and two levels of transparency: the darkest red is a little more opaque (201) than the other four (148).
//With this version the animation gives those same five colors with those same alpha values, so its pixels are the ones of the textures:
//the heat is split into five bands, from the darkest red to the yellow. The limits of the bands are the heats that give the same share
//of each color as the texture (15 %, 36 %, 29 %, 11 % and 9 % of its 256 pixels), measured on the animation itself.
struct LavaPalette {
	static bool_t isClassic() {
		return TexturePack::variantIs(TEXTURE_BLOCK_LAVA, "Classic 0.0.12a");
	}
	//Writes the RGBA pixel (4 bytes) of a heat between 0 and 1
	static void classicPixel(float heat, uint8_t* out) {
		static const uint8_t COLORS[5][4] = {
			{206, 0, 0, 201},
			{255, 0, 0, 148},
			{255, 90, 0, 148},
			{255, 164, 0, 148},
			{255, 255, 0, 148}
		};
		int32_t band = 4;
		if(heat < 0.455f) band = 0;
		else if(heat < 0.610f) band = 1;
		else if(heat < 0.757f) band = 2;
		else if(heat < 0.861f) band = 3;
		out[0] = COLORS[band][0];
		out[1] = COLORS[band][1];
		out[2] = COLORS[band][2];
		out[3] = COLORS[band][3];
	}
};
