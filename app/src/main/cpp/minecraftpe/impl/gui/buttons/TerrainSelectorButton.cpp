#include <gui/buttons/TerrainSelectorButton.hpp>
#include <Minecraft.hpp>
#include <rendering/Tesselator.hpp>
#include <rendering/Textures.hpp>
#include <unigl.hpp>

//The arrows are sprites of assets/images/goldenpe/gui: select_arrow_left.png and select_arrow_right.png (8 x 15 pixels)
enum {
	ARROW_WIDTH = 8,
	ARROW_HEIGHT = 15
};

TerrainSelectorArrowButton::TerrainSelectorArrowButton(int32_t id, bool_t pointsRight) : Touch::TButton(id, "", 0) {
	this->pointsRight = pointsRight;
}

void TerrainSelectorArrowButton::renderFace(struct Minecraft* mc, int32_t mouseX, int32_t mouseY) {
	//Same colors and pressed offset that the text of the buttons has
	bool_t down = this->active && this->pressed && this->isInside(mouseX, mouseY);
	uint32_t rgb = 0xFFFFFF;
	if(!this->active) rgb = 0x808080;
	else if(down) rgb = 0xFFFFA0;

	const char* texture = this->pointsRight ? "goldenpe/gui/select_arrow_right.png" : "goldenpe/gui/select_arrow_left.png";
	if(!mc->texturesPtr->loadAndBindTexture(texture)) return;

	//Centered in the button, moved one pixel when it is pressed
	float x = (float)(this->posX + (this->width - ARROW_WIDTH) / 2 + (down ? 1 : 0));
	float y = (float)(this->posY + (this->height - ARROW_HEIGHT) / 2 + (down ? 1 : 0));
	float w = (float)ARROW_WIDTH;
	float h = (float)ARROW_HEIGHT;

	glColor4f(1, 1, 1, 1);
	Tesselator::instance.begin(4);
	Tesselator::instance.color(rgb);
	Tesselator::instance.vertexUV(x, y, this->zLayer, 0.0f, 0.0f);
	Tesselator::instance.vertexUV(x, y + h, this->zLayer, 0.0f, 1.0f);
	Tesselator::instance.vertexUV(x + w, y + h, this->zLayer, 1.0f, 1.0f);
	Tesselator::instance.vertexUV(x + w, y, this->zLayer, 1.0f, 0.0f);
	Tesselator::instance.draw(1);
}

TerrainSelectorNameButton::TerrainSelectorNameButton(int32_t id, const std::string& name) : Touch::TButton(id, name, 0) {
}
