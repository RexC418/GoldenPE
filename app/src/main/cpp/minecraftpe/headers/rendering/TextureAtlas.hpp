#pragma once
#include <rendering/TextureAtlasTextureItem.hpp>
#include <rendering/TextureUVCoordinateSet.hpp>
#include <json/value.h>
#include <unordered_map>
#include <string>

struct TextureAtlasTextureItem;
struct TextureAtlas{
	std::string path;
	std::unordered_map<std::string, TextureAtlasTextureItem> field_4;

	TextureAtlas(const std::string&);
	TextureUVCoordinateSet _parseJSON(const Json::Value&);
	TextureAtlasTextureItem* getTextureItem(const std::string&);
	void load(struct NinecraftApp*);
	//The terrain atlas: the items of BLOCK_TEXTURE_TABLE, with the positions of the tiles in the 512 x 256 atlas
	void loadBlockTable();
};
