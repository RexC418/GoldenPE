#pragma once
#include <tile/Tile.hpp>
#include <tile/material/Material.hpp>
#include <rendering/TexturePack.hpp>
#include <rendering/TextureAtlasTextureItem.hpp>

//Blocks of metal and of coal. The Block of Iron and the Block of Gold have three textures with the Classic 0.26 version of the Textures
//screen: the sides, the top and the bottom. With the other versions (and every other block) one texture is on all the faces.
struct MetalTile : Tile{
	TextureUVCoordinateSet topUV, bottomUV;
	int32_t textureBlock;	//the block of the Textures screen with the three textures, -1 when the block has only one

	MetalTile(int32_t id, const std::string& a3) : Tile(id, a3, Material::metal) {
		this->textureBlock = -1;
		if(a3 == "iron_block") this->textureBlock = TEXTURE_BLOCK_IRON_BLOCK;
		else if(a3 == "gold_block") this->textureBlock = TEXTURE_BLOCK_GOLD_BLOCK;
		if(this->textureBlock >= 0) {
			//The tiles name_1 (top) and name_2 (bottom) of the atlas (BlockTextureTable)
			this->topUV = *this->getTextureItem(a3 + "_1")->getUV(0);
			this->bottomUV = *this->getTextureItem(a3 + "_2")->getUV(0);
		}
	}

	virtual ~MetalTile(){}
	virtual TextureUVCoordinateSet* getTexture(int32_t face) {
		if(this->textureBlock >= 0 && TexturePack::variantIs(this->textureBlock, "Classic 0.26")) {
			if(face == 1) return &this->topUV;
			if(face == 0) return &this->bottomUV;
		}
		return &this->textureUV;
	}

};
