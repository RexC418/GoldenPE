#include <gui/screens/TexturesScreen.hpp>
#include <gui/screens/GoldenPEFeaturesScreen.hpp>
#include <AppPlatform.hpp>
#include <GoldenPESettings.hpp>
#include <Minecraft.hpp>
#include <cpputils.hpp>
#include <rendering/GameRenderer.hpp>
#include <rendering/ItemInHandRenderer.hpp>
#include <gui/NinePatchFactory.hpp>
#include <gui/NinePatchLayer.hpp>
#include <gui/buttons/Touch_TButton.hpp>
#include <gui/buttons/Touch_THeader.hpp>
#include <gui/elements/Label.hpp>
#include <rendering/TexturePack.hpp>
#include <rendering/Tesselator.hpp>
#include <rendering/Textures.hpp>
#include <rendering/Font.hpp>
#include <input/Mouse.hpp>
#include <input/MouseAction.hpp>
#include <util/IntRectangle.hpp>
#include <math.h>

//The blocks are in columns, as in the reference of the screen: four of them when the texts fit, and three otherwise
static const int32_t MAX_COLUMNS = 4;
static const int32_t MIN_COLUMNS = 2;

TexturesScreen::TexturesScreen()
	: Screen() {
	this->header = this->backButton = 0;
	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		this->blockButtons[i] = 0;
		this->blockLabels[i] = 0;
	}
	this->panel = 0;
	this->panelY = 0;
	this->scrollY = 0;
	this->maxScroll = 0;
	this->scrollPos = this->scrollSpeed = 0;
	this->dragStartMs = this->dragLastMs = 0;
	this->scrollTimer.ticksPerSecond = 60;
	this->scrollTimer.timeScale = 1;
	this->scrollTimer.adjustTime = 1;
	this->scrollTimer.passedTime = 0;
	this->scrollTimer.lastMs = this->scrollTimer.lastMsSysTime = getTimeMs();
	this->scrollTimer.lastTime = (float)this->scrollTimer.lastMs / 1000;
	this->dragging = 0;
	this->dragMoved = 0;
	this->dragStartX = this->dragStartY = this->dragStartScroll = 0;
}
TexturesScreen::~TexturesScreen() {
	safeRemove<Button>(this->header);
	safeRemove<Button>(this->backButton);
	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		safeRemove<Button>(this->blockButtons[i]);
		safeRemove<Label>(this->blockLabels[i]);
	}
	safeRemove<NinePatchLayer>(this->panel);
}
//Back to the GoldenPE Features screen, the one it was opened from
void TexturesScreen::closeScreen() {
	this->minecraft->setScreen(new GoldenPEFeaturesScreen());
}
void TexturesScreen::refreshTexts() {
	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		this->blockButtons[i]->setMsg(TexturePack::variantName(i, TexturePack::selectedVariant(i)));
	}
}
//The buttons that are on the screen (the header and the Back button are the last ones, so they are drawn over the content)
void TexturesScreen::rebuildButtonList() {
	this->buttons.clear();
	this->field_2C.clear();
	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		this->buttons.push_back(this->blockButtons[i]);
		this->field_2C.push_back(this->blockButtons[i]);
	}
	this->buttons.push_back(this->header);
	this->buttons.push_back(this->backButton);
	this->field_2C.push_back(this->backButton);
}
void TexturesScreen::init() {
	this->header = new Touch::THeader(0, "Textures");

	this->backButton = new Touch::TButton(ID_BACK, "Back", 0);
	this->backButton->width = 38;
	this->backButton->height = 18;
	((Touch::TButton*)this->backButton)->init(this->minecraft);

	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		this->blockButtons[i] = new Touch::TButton(ID_BLOCK + i, "", 0);
		((Touch::TButton*)this->blockButtons[i])->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 60, BUTTON_HEIGHT);
		this->blockLabels[i] = new Label(TexturePack::blockName(i), this->minecraft, -1, 0, 0, 0, 1);
	}

	NinePatchFactory factory(this->minecraft->texturesPtr, "gui/spritesheet.png");
	this->panel = factory.createSymmetrical({34, 43, 14, 14}, 3, 3, 32, 32);

	this->refreshTexts();
	this->rebuildButtonList();
	//The music of the screen. It stops when the screen is closed.
	this->minecraft->platform()->playMusic("sound/goldenpe/textures_screen/complex");
}
void TexturesScreen::removed() {
	this->minecraft->platform()->stopMusic();
}
//How many columns the blocks have in a content of that width: four, or fewer when the name of a version does not fit in its button
//(for example "Classic 0.0.19a_01") or the name of a block does not fit in its cell
int32_t TexturesScreen::columnCount(int32_t width) {
	int32_t widestLabel = 0, widestButton = 0;
	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		int32_t w = this->minecraft->font->width(TexturePack::blockName(i));
		if(w > widestLabel) widestLabel = w;
		for(int32_t v = 0; v < TexturePack::variantCount(i); ++v) {
			w = this->minecraft->font->width(TexturePack::variantName(i, v));
			if(w > widestButton) widestButton = w;
		}
	}
	for(int32_t columns = MAX_COLUMNS; columns > MIN_COLUMNS; --columns) {
		int32_t cell = width / columns;
		if(widestButton + 12 <= cell - 8 && widestLabel + 4 <= cell) return columns;
	}
	//Even three columns are too narrow: the texts are as wide as the content allows
	return MIN_COLUMNS + 1;
}
//Places the blocks in a grid: the name above and the button below. A row with fewer blocks is centered.
//The content starts under the header, moved by the scroll. Returns the bottom of the content (with the scroll applied).
int32_t TexturesScreen::layoutContent() {
	int32_t w = this->width - 20;
	if(w > 360) w = 360;
	int32_t x = this->width / 2 - w / 2;
	int32_t columns = this->columnCount(w);
	int32_t cell = w / columns;
	int32_t y = this->panelY + 8 - this->scrollY;

	for(int32_t first = 0; first < TEXTURE_BLOCK_COUNT; first += columns) {
		int32_t count = TEXTURE_BLOCK_COUNT - first < columns ? TEXTURE_BLOCK_COUNT - first : columns;
		int32_t left = x + (columns - count) * cell / 2;
		for(int32_t col = 0; col < count; ++col) {
			int32_t i = first + col;
			int32_t cellX = left + col * cell;

			Label* label = this->blockLabels[i];
			label->posX = cellX + cell / 2 - label->width / 2;
			label->posY = y;

			Button* button = this->blockButtons[i];
			button->posX = cellX + 4;
			button->posY = y + LABEL_HEIGHT;
			button->width = cell - 8;
			button->height = BUTTON_HEIGHT;
		}
		y += LABEL_HEIGHT + BUTTON_HEIGHT + ROW_GAP;
	}
	return y;
}
void TexturesScreen::setupPositions() {
	this->backButton->posX = 4;
	this->backButton->posY = 4;
	this->header->posX = 0;
	this->header->posY = 0;
	this->header->width = this->width;
	this->header->height = this->backButton->height + 8;
	this->panelY = this->header->height + 4;

	int32_t bottom = this->layoutContent();
	//The content can be scrolled until its last row is at the bottom of the screen.
	//Past its top or its bottom the content is not clamped here: the bounce brings it back in the steps.
	this->maxScroll = bottom + this->scrollY - (this->height - 4);
	if(this->maxScroll < 0) this->maxScroll = 0;

	//The panel is the screen: it scrolls with the content (its top goes under the header) and its bottom stays
	//at the bottom of the screen, or at the end of the content when that is lower
	int32_t panelTop = this->panelY - this->scrollY;
	int32_t panelBottom = this->height - 2;
	if(bottom > panelBottom) panelBottom = bottom;
	int32_t panelHeight = panelBottom - panelTop;
	if(panelHeight < 20) panelHeight = 20;
	this->panel->setSize((float)this->width - 10.0f, (float)panelHeight);
}
void TexturesScreen::render(int32_t mouseX, int32_t mouseY, float partialTicks) {
	//Every frame, as the Options pane: the finger moves the content and the inertia goes on, in steps of 1/60 s
	this->scrollTimer.advanceTime();
	this->followFinger();
	for(int32_t i = 0; i < this->scrollTimer.ticks; ++i) {
		this->stepScroll();
	}
	this->showScroll();
	this->renderMenuBackground(partialTicks);
	this->panel->draw(Tesselator::instance, 5.0f, (float)(this->panelY - this->scrollY));
	//The labels are drawn before the buttons, and the header is drawn over them (it covers what is scrolled under it)
	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		this->blockLabels[i]->render(this->minecraft, mouseX, mouseY);
	}
	Screen::render(mouseX, mouseY, partialTicks);
}
//Every texture change is saved and the terrain atlas is built again with the new versions
void TexturesScreen::applyTextureChange() {
	GoldenPESettings::save();
	TexturePack::apply();
	this->minecraft->texturesPtr->unloadTerrainAtlas();
	//The items in hand keep their models built with the old textures until they are cleared
	if(this->minecraft->gameRenderer && this->minecraft->gameRenderer->itemInHandRenderer) {
		this->minecraft->gameRenderer->itemInHandRenderer->clearItemModels();
	}
	this->refreshTexts();
}
bool_t TexturesScreen::handleBackEvent(bool_t a2) {
	if(!a2) {
		this->closeScreen();
	}
	return 1;
}
void TexturesScreen::buttonClicked(Button* button) {
	if(button == this->backButton) {
		this->closeScreen();
		return;
	}
	for(int32_t i = 0; i < TEXTURE_BLOCK_COUNT; ++i) {
		if(button == this->blockButtons[i]) {
			//The next version of the block, MCPE 0.8.1 after the last one
			GoldenPESettings::textureVariant[i] = (TexturePack::selectedVariant(i) + 1) % TexturePack::variantCount(i);
			this->applyTextureChange();
			return;
		}
	}
}
//The edges of the content are its top (0) and its bottom (maxScroll). Past them the content bounces back, as in ScrollingPane:
//the finger pulls it half as far as it goes.
static float bounceDrag(float scroll, int32_t maxScroll) {
	if(scroll < 0) return scroll * 0.5f;
	if(scroll > (float)maxScroll) return (float)maxScroll + (scroll - (float)maxScroll) * 0.5f;
	return scroll;
}
//The content is put back between its edges (a press does it, as ScrollingPane::beginTracking)
static float snapScroll(float scroll, int32_t maxScroll) {
	if(scroll < 0) return 0;
	if(scroll > (float)maxScroll) return (float)maxScroll;
	return scroll;
}
//How far the content still has to move to be between its edges: 0 when it is inside them
static float distanceToEdge(float scroll, int32_t maxScroll) {
	if(scroll < 0) return -scroll;
	if(scroll > (float)maxScroll) return (float)maxScroll - scroll;
	return 0;
}
//The finger, read every frame like ScrollingPane::handleUserInput does (the button events come only at the ticks).
//The button where the press started is not clicked once the finger has moved: it is a scroll.
void TexturesScreen::followFinger() {
	if(!this->dragging) return;
	int32_t y = (int32_t)Mouse::getY() * this->height / this->minecraft->height - 1;
	int32_t delta = y - this->dragStartY;
	if(!this->dragMoved) {
		if(delta > -5 && delta < 5) return;
		this->dragMoved = 1;
		if(this->lastPressedButton) {
			this->lastPressedButton->released(this->dragStartX, this->dragStartY);
			this->lastPressedButton = 0;
		}
	}
	float scroll = bounceDrag(this->dragStartScroll - (float)delta, this->maxScroll);
	if(scroll != this->scrollPos) {
		this->scrollPos = scroll;
		this->dragLastMs = getTimeMs();
	}
}
//The finger is lifted: the content goes on with the speed of the finger, as ScrollingPane::touchesEnded does.
//The speed is the way covered from the press divided by the time of the press. A finger that stopped before it was lifted leaves no speed.
//A content past its edge is let go in any case: it bounces back from there.
void TexturesScreen::endDrag() {
	this->dragging = 0;
	this->scrollSpeed = 0;
	if(!this->dragMoved) return;
	int32_t now = getTimeMs();
	bool_t outside = distanceToEdge(this->scrollPos, this->maxScroll) != 0;
	if(!outside && now - this->dragLastMs > 100) return;
	float steps = (float)(now - this->dragStartMs) / 15.0f;
	if(steps < 1.0f) steps = 1.0f;
	float speed = (this->scrollPos - this->dragStartScroll) / steps;
	//a slow move inside the content stops at once
	if(outside || fabsf(speed) > 0.3333f) this->scrollSpeed = speed;
}
//One step of the inertia (ScrollingPane::stepThroughDecelerationAnimation): the content moves by its speed and the speed falls 5% every step.
//Past the top or the bottom the bounce pulls the content back: 8% of the way while it moves towards the edge, 3% of the way otherwise.
void TexturesScreen::stepScroll() {
	if(this->dragging) return;
	if(this->scrollSpeed == 0 && distanceToEdge(this->scrollPos, this->maxScroll) == 0) return;
	this->scrollPos += this->scrollSpeed;
	this->scrollSpeed *= 0.95f;
	float distance = distanceToEdge(this->scrollPos, this->maxScroll);
	if(distance != 0 && fabsf(distance) < 0.05f && fabsf(this->scrollSpeed) < 0.05f) {
		//settled just past the edge: it is put exactly there, so the steps stop
		this->scrollPos = snapScroll(this->scrollPos, this->maxScroll);
		this->scrollSpeed = 0;
	} else if(distance != 0) {
		if(distance * this->scrollSpeed > 0) this->scrollSpeed = distance * 0.08f;
		else this->scrollSpeed += distance * 0.03f;
	} else if(fabsf(this->scrollSpeed) < 0.05f) {
		this->scrollSpeed = 0;
	}
}
//Draws the content at its scroll, rounded to the pixel
void TexturesScreen::showScroll() {
	int32_t y = (int32_t)floorf(this->scrollPos + 0.5f);
	if(y != this->scrollY) {
		this->scrollY = y;
		this->setupPositions();
	}
}
void TexturesScreen::mouseClicked(int32_t x, int32_t y, int32_t button) {
	//Under the header only the Back button can be pressed: the content goes behind it when it is scrolled
	if(y < this->header->height && !this->backButton->isInside(x, y)) return;
	if(button == 1) {
		this->dragging = 1;
		this->dragMoved = 0;
		this->dragStartX = x;
		this->dragStartY = y;
		//a press stops the inertia, and a content past its edge goes back inside at once, as in the Options pane
		this->scrollSpeed = 0;
		this->scrollPos = snapScroll(this->scrollPos, this->maxScroll);
		this->dragStartScroll = this->scrollPos;
		this->dragStartMs = this->dragLastMs = getTimeMs();
	}
	Screen::mouseClicked(x, y, button);
}
void TexturesScreen::mouseReleased(int32_t x, int32_t y, int32_t button) {
	if(button == 1) {
		bool_t wasScroll = this->dragging && this->dragMoved;
		if(this->dragging) this->endDrag();
		if(wasScroll) return;
	}
	if(y < this->header->height && !this->backButton->isInside(x, y)) return;
	Screen::mouseReleased(x, y, button);
}
