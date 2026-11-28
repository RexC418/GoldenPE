#include <gui/screens/GoldenPEFeaturesScreen.hpp>
#include <AppPlatform.hpp>
#include <GoldenPESettings.hpp>
#include <Minecraft.hpp>
#include <cpputils.hpp>
#include <rendering/GameRenderer.hpp>
#include <rendering/ItemInHandRenderer.hpp>
#include <gui/NinePatchFactory.hpp>
#include <gui/NinePatchLayer.hpp>
#include <gui/ScreenId.hpp>
#include <gui/buttons/TerrainSelectorButton.hpp>
#include <gui/buttons/Touch_TButton.hpp>
#include <gui/buttons/Touch_THeader.hpp>
#include <gui/elements/Label.hpp>
#include <gui/elements/TextBox.hpp>
#include <input/Mouse.hpp>
#include <input/MouseAction.hpp>
#include <rendering/TexturePack.hpp>
#include <rendering/Tesselator.hpp>
#include <rendering/Textures.hpp>
#include <util/IntRectangle.hpp>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum {
	ID_BACK = 1,
	ID_TEX_LEFT,
	ID_TEX_RIGHT,
	ID_TEX_NAME,
	ID_OAK,
	ID_COBBLESTONE,
	ID_GRASS,
	ID_MOSSY,
	ID_STEVES,
	ID_STEVE_BUTTON,
	ID_NATURAL
};
static const char* TEXTURE_PACK_NAMES[2] = {"MCPE 0.8.1 Textures", "Minecraft Pre-Classic Textures"};
static const char* OAK_NAMES[2] = {"RD-20090515", "RD-161348"};
static const char* COBBLESTONE_NAMES[2] = {"RD-132211", "RD-20090515"};
static const char* GRASS_NAMES[2] = {"RD-132211", "RD-20090515"};
static const char* MOSSY_NAMES[2] = {"RD-132211", "RD-20090515"};

GoldenPEFeaturesScreen::GoldenPEFeaturesScreen()
	: Screen() {
	this->header = this->backButton = this->texLeft = this->texRight = this->texName = 0;
	this->oakButton = this->cobblestoneButton = this->grassButton = this->mossyButton = 0;
	this->steveToggle = this->naturalToggle = this->steveButtonToggle = 0;
	this->steveAmount = 0;
	this->texTitle = this->stevesTitle = this->oakLabel = this->cobblestoneLabel = this->grassLabel = this->mossyLabel = 0;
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
GoldenPEFeaturesScreen::~GoldenPEFeaturesScreen() {
	safeRemove<Button>(this->header);
	safeRemove<Button>(this->backButton);
	safeRemove<Button>(this->texLeft);
	safeRemove<Button>(this->texRight);
	safeRemove<Button>(this->texName);
	safeRemove<Button>(this->oakButton);
	safeRemove<Button>(this->cobblestoneButton);
	safeRemove<Button>(this->grassButton);
	safeRemove<Button>(this->mossyButton);
	safeRemove<Button>(this->steveToggle);
	safeRemove<Button>(this->naturalToggle);
	safeRemove<Button>(this->steveButtonToggle);
	safeRemove<TextBox>(this->steveAmount);
	safeRemove<Label>(this->texTitle);
	safeRemove<Label>(this->stevesTitle);
	safeRemove<Label>(this->oakLabel);
	safeRemove<Label>(this->cobblestoneLabel);
	safeRemove<Label>(this->grassLabel);
	safeRemove<Label>(this->mossyLabel);
	safeRemove<NinePatchLayer>(this->panel);
}
bool_t GoldenPEFeaturesScreen::preClassicSelected() {
	return GoldenPESettings::texturePack == 1;
}
//The text box of the natural spawn is only there when the Steves are on and the natural spawn too
bool_t GoldenPEFeaturesScreen::steveAmountVisible() {
	return GoldenPESettings::steveEnabled && GoldenPESettings::naturalSteves;
}
void GoldenPEFeaturesScreen::closeScreen() {
	this->minecraft->screenChooser.setScreen(START_MENU_SCREEN);
}
void GoldenPEFeaturesScreen::refreshTexts() {
	this->texName->setMsg(TEXTURE_PACK_NAMES[GoldenPESettings::texturePack ? 1 : 0]);
	this->oakButton->setMsg(OAK_NAMES[GoldenPESettings::oakPlanksTexture ? 1 : 0]);
	this->cobblestoneButton->setMsg(COBBLESTONE_NAMES[GoldenPESettings::cobblestoneTexture ? 1 : 0]);
	this->grassButton->setMsg(GRASS_NAMES[GoldenPESettings::grassBlockTexture ? 1 : 0]);
	this->mossyButton->setMsg(MOSSY_NAMES[GoldenPESettings::mossyCobblestoneTexture ? 1 : 0]);
	this->steveToggle->setMsg(GoldenPESettings::steveEnabled ? "Steves: ON" : "Steves: OFF");
	this->naturalToggle->setMsg(GoldenPESettings::naturalSteves ? "Natural Steve Spawn: ON" : "Natural Steve Spawn: OFF");
	this->steveButtonToggle->setMsg(GoldenPESettings::steveButton ? "Steve Spawn Button: ON" : "Steve Spawn Button: OFF");
}
//The buttons that are on the screen (the header and the Back button are the last ones, so they are drawn over the content)
void GoldenPEFeaturesScreen::rebuildButtonList() {
	this->buttons.clear();
	this->field_2C.clear();
	this->buttons.push_back(this->texLeft);
	this->buttons.push_back(this->texName);
	this->buttons.push_back(this->texRight);
	this->field_2C.push_back(this->texLeft);
	this->field_2C.push_back(this->texRight);
	if(this->preClassicSelected()) {
		this->buttons.push_back(this->oakButton);
		this->buttons.push_back(this->cobblestoneButton);
		this->buttons.push_back(this->grassButton);
		this->buttons.push_back(this->mossyButton);
		this->field_2C.push_back(this->oakButton);
		this->field_2C.push_back(this->cobblestoneButton);
		this->field_2C.push_back(this->grassButton);
		this->field_2C.push_back(this->mossyButton);
	}
	this->buttons.push_back(this->steveToggle);
	this->field_2C.push_back(this->steveToggle);
	if(GoldenPESettings::steveEnabled) {
		this->buttons.push_back(this->naturalToggle);
		this->buttons.push_back(this->steveButtonToggle);
		this->field_2C.push_back(this->naturalToggle);
		this->field_2C.push_back(this->steveButtonToggle);
	}
	this->buttons.push_back(this->header);
	this->buttons.push_back(this->backButton);
	this->field_2C.push_back(this->backButton);
}
void GoldenPEFeaturesScreen::init() {
	this->header = new Touch::THeader(0, "GoldenPE Features");

	this->backButton = new Touch::TButton(ID_BACK, "Back", 0);
	this->backButton->width = 38;
	this->backButton->height = 18;
	((Touch::TButton*)this->backButton)->init(this->minecraft);

	//Texture pack: [<] [texture pack] [>]
	this->texLeft = new TerrainSelectorArrowButton(ID_TEX_LEFT, 0);
	this->texRight = new TerrainSelectorArrowButton(ID_TEX_RIGHT, 1);
	this->texName = new TerrainSelectorNameButton(ID_TEX_NAME, TEXTURE_PACK_NAMES[0]);
	((Touch::TButton*)this->texLeft)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, ROW_HEIGHT, ROW_HEIGHT);
	((Touch::TButton*)this->texRight)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, ROW_HEIGHT, ROW_HEIGHT);
	((Touch::TButton*)this->texName)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 100, ROW_HEIGHT);

	//Pre-Classic textures: one button for every block, in the same row
	this->oakButton = new Touch::TButton(ID_OAK, "", 0);
	this->cobblestoneButton = new Touch::TButton(ID_COBBLESTONE, "", 0);
	this->grassButton = new Touch::TButton(ID_GRASS, "", 0);
	this->mossyButton = new Touch::TButton(ID_MOSSY, "", 0);
	((Touch::TButton*)this->oakButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 60, SUB_HEIGHT);
	((Touch::TButton*)this->cobblestoneButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 60, SUB_HEIGHT);
	((Touch::TButton*)this->grassButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 60, SUB_HEIGHT);
	((Touch::TButton*)this->mossyButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 60, SUB_HEIGHT);

	//"Steves": four parts, see the reference of the GoldenPE Features screen
	this->steveToggle = new Touch::TButton(ID_STEVES, "", 0);
	this->naturalToggle = new Touch::TButton(ID_NATURAL, "", 0);
	this->steveButtonToggle = new Touch::TButton(ID_STEVE_BUTTON, "", 0);
	((Touch::TButton*)this->steveToggle)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 200, ROW_HEIGHT);
	((Touch::TButton*)this->naturalToggle)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 100, ROW_HEIGHT);
	((Touch::TButton*)this->steveButtonToggle)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 100, ROW_HEIGHT);

	//The text box works like the ones of the Create World screen
	this->steveAmount = new TextBox(this->minecraft, "Steves (10 - 100)", 3, TextBox::numberChars, strlen(TextBox::numberChars), 0, 0, 0);
	char amount[16];
	sprintf(amount, "%d", (int)GoldenPESettings::clampSteveCount(GoldenPESettings::steveCount));
	this->steveAmount->text = amount;

	this->texTitle = new Label("Textures", this->minecraft, -1, 0, 0, 0, 1);
	this->stevesTitle = new Label("Steves", this->minecraft, -1, 0, 0, 0, 1);
	this->oakLabel = new Label("Oak Planks", this->minecraft, -1, 0, 0, 0, 1);
	this->cobblestoneLabel = new Label("Cobblestone", this->minecraft, -1, 0, 0, 0, 1);
	this->grassLabel = new Label("Grass Block", this->minecraft, -1, 0, 0, 0, 1);
	this->mossyLabel = new Label("Mossy Cobblestone", this->minecraft, -1, 0, 0, 0, 1);

	NinePatchFactory factory(this->minecraft->texturesPtr, "gui/spritesheet.png");
	this->panel = factory.createSymmetrical({34, 43, 14, 14}, 3, 3, 32, 32);

	this->refreshTexts();
	this->rebuildButtonList();
	//The music of the screen. It stops when the screen is closed.
	this->minecraft->platform()->playMusic("sound/goldenpe/goldenpe_features_screen/menu_options");
}
void GoldenPEFeaturesScreen::removed() {
	this->validateSteveAmount();
	GoldenPESettings::save();
	this->minecraft->platform()->stopMusic();
}
//Places the content under the header, moved by the scroll. Returns the bottom of the content (with the scroll applied).
int32_t GoldenPEFeaturesScreen::layoutContent() {
	int32_t w = this->width - 20;
	if(w > 360) w = 360;
	int32_t x = this->width / 2 - w / 2;
	int32_t y = this->panelY + 8 - this->scrollY;

	this->texTitle->posX = this->width / 2 - this->texTitle->width / 2;
	this->texTitle->posY = y;
	y += 12;
	this->texLeft->posX = x;
	this->texName->posX = x + ROW_HEIGHT;
	this->texRight->posX = x + w - ROW_HEIGHT;
	this->texLeft->posY = this->texName->posY = this->texRight->posY = y;
	this->texLeft->width = this->texRight->width = ROW_HEIGHT;
	this->texName->width = w - ROW_HEIGHT * 2;
	this->texLeft->height = this->texName->height = this->texRight->height = ROW_HEIGHT;
	y += ROW_HEIGHT + 4;

	if(this->preClassicSelected()) {
		//Four blocks in a row, one next to the other: their name above and the button below
		int32_t part = w / 4;
		int32_t widths[4] = {part, part, part, w - part * 3};
		Button* subButtons[4] = {this->oakButton, this->cobblestoneButton, this->grassButton, this->mossyButton};
		Label* labels[4] = {this->oakLabel, this->cobblestoneLabel, this->grassLabel, this->mossyLabel};
		int32_t left = x;
		for(int32_t i = 0; i < 4; ++i) {
			labels[i]->posX = left + widths[i] / 2 - labels[i]->width / 2;
			labels[i]->posY = y;
			subButtons[i]->posX = left;
			subButtons[i]->posY = y + 10;
			subButtons[i]->width = widths[i];
			subButtons[i]->height = SUB_HEIGHT;
			left += widths[i];
		}
		y += 10 + SUB_HEIGHT + 6;
	}

	this->stevesTitle->posX = this->width / 2 - this->stevesTitle->width / 2;
	this->stevesTitle->posY = y;
	y += 12;
	//Part 0: the mob, all the width
	this->steveToggle->posX = x;
	this->steveToggle->posY = y;
	this->steveToggle->width = w;
	this->steveToggle->height = ROW_HEIGHT;
	y += ROW_HEIGHT + 4;
	if(GoldenPESettings::steveEnabled) {
		//Part 1 (natural spawn) and part 2 (the button of the player screen): the two halves
		int32_t half = w / 2;
		this->naturalToggle->posX = x;
		this->naturalToggle->posY = y;
		this->naturalToggle->width = half;
		this->naturalToggle->height = ROW_HEIGHT;
		this->steveButtonToggle->posX = x + half;
		this->steveButtonToggle->posY = y;
		this->steveButtonToggle->width = w - half;
		this->steveButtonToggle->height = ROW_HEIGHT;
		y += ROW_HEIGHT + 4;
		if(GoldenPESettings::naturalSteves) {
			//Part 3: under the natural spawn button
			int32_t boxWidth = half / 2;
			this->steveAmount->width = boxWidth;
			this->steveAmount->height = TEXT_BOX_HEIGHT;
			this->steveAmount->posX = x + half / 2 - boxWidth / 2;
			this->steveAmount->posY = y;
			y += TEXT_BOX_HEIGHT + 4;
		}
	}
	return y + 4;
}
void GoldenPEFeaturesScreen::setupPositions() {
	this->backButton->posX = 4;
	this->backButton->posY = 4;
	this->header->posX = 0;
	this->header->posY = 0;
	this->header->width = this->width;
	this->header->height = this->backButton->height + 8;
	this->panelY = this->header->height + 4;

	int32_t bottom = this->layoutContent();
	//The content can be scrolled until its last line is at the bottom of the screen.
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
void GoldenPEFeaturesScreen::render(int32_t mouseX, int32_t mouseY, float partialTicks) {
	//Every frame, as the Options pane: the finger moves the content and the inertia goes on, in steps of 1/60 s
	this->scrollTimer.advanceTime();
	this->followFinger();
	for(int32_t i = 0; i < this->scrollTimer.ticks; ++i) {
		this->stepScroll();
	}
	this->showScroll();
	if(this->steveAmountVisible() && this->steveAmount->suppressOtherGUI()) {
		//Editing the text: only the text box is shown
		this->renderBackground(0);
		this->steveAmount->topRender(this->minecraft, mouseX, mouseY);
		return;
	}
	this->renderMenuBackground(partialTicks);
	this->panel->draw(Tesselator::instance, 5.0f, (float)(this->panelY - this->scrollY));
	//The labels and the text box are drawn before the buttons: the header covers what is scrolled under it
	this->texTitle->render(this->minecraft, mouseX, mouseY);
	if(this->preClassicSelected()) {
		this->oakLabel->render(this->minecraft, mouseX, mouseY);
		this->cobblestoneLabel->render(this->minecraft, mouseX, mouseY);
		this->grassLabel->render(this->minecraft, mouseX, mouseY);
		this->mossyLabel->render(this->minecraft, mouseX, mouseY);
	}
	this->stevesTitle->render(this->minecraft, mouseX, mouseY);
	if(this->steveAmountVisible()) {
		this->steveAmount->render(this->minecraft, mouseX, mouseY);
	}
	Screen::render(mouseX, mouseY, partialTicks);
}
//The number of the text box is kept between 10 and 100
void GoldenPEFeaturesScreen::validateSteveAmount() {
	if(this->steveAmount->suppressOtherGUI()) return;
	int32_t value = GoldenPESettings::clampSteveCount(atoi(this->steveAmount->text.c_str()));
	if(this->steveAmount->text.empty() || value != atoi(this->steveAmount->text.c_str()) || value != GoldenPESettings::steveCount) {
		char amount[16];
		sprintf(amount, "%d", (int)value);
		this->steveAmount->text = amount;
	}
	GoldenPESettings::steveCount = value;
}
void GoldenPEFeaturesScreen::tick() {
	Screen::tick();
	this->steveAmount->tick(this->minecraft);
	if(this->steveAmountVisible()) {
		this->validateSteveAmount();
	}
}
void GoldenPEFeaturesScreen::applyTextureChange(bool_t atlasChanged) {
	GoldenPESettings::save();
	TexturePack::apply();
	if(atlasChanged) {
		this->minecraft->texturesPtr->unloadTerrainAtlas();
	}
	//The items in hand keep their models built with the old textures until they are cleared
	if(this->minecraft->gameRenderer && this->minecraft->gameRenderer->itemInHandRenderer) {
		this->minecraft->gameRenderer->itemInHandRenderer->clearItemModels();
	}
	this->refreshTexts();
	this->rebuildButtonList();
	this->setupPositions();
}
bool_t GoldenPEFeaturesScreen::handleBackEvent(bool_t a2) {
	if(!a2 && (!this->steveAmountVisible() || !this->steveAmount->suppressOtherGUI() || !this->steveAmount->backPressed(this->minecraft, 0))) {
		this->closeScreen();
	}
	return 1;
}
void GoldenPEFeaturesScreen::buttonClicked(Button* button) {
	if(button == this->backButton) {
		this->closeScreen();
	} else if(button == this->texLeft || button == this->texRight) {
		GoldenPESettings::texturePack = GoldenPESettings::texturePack ? 0 : 1;
		this->applyTextureChange(1);
	} else if(button == this->oakButton) {
		GoldenPESettings::oakPlanksTexture = GoldenPESettings::oakPlanksTexture ? 0 : 1;
		this->applyTextureChange(0);
	} else if(button == this->cobblestoneButton) {
		GoldenPESettings::cobblestoneTexture = GoldenPESettings::cobblestoneTexture ? 0 : 1;
		this->applyTextureChange(0);
	} else if(button == this->grassButton) {
		GoldenPESettings::grassBlockTexture = GoldenPESettings::grassBlockTexture ? 0 : 1;
		this->applyTextureChange(0);
	} else if(button == this->mossyButton) {
		GoldenPESettings::mossyCobblestoneTexture = GoldenPESettings::mossyCobblestoneTexture ? 0 : 1;
		this->applyTextureChange(0);
	} else if(button == this->steveToggle) {
		GoldenPESettings::steveEnabled = GoldenPESettings::steveEnabled ? 0 : 1;
		GoldenPESettings::save();
		this->minecraft->_reloadInput(); //the button of the player screen is created with the input
		this->refreshTexts();
		this->rebuildButtonList();
		this->setupPositions();
	} else if(button == this->steveButtonToggle) {
		GoldenPESettings::steveButton = GoldenPESettings::steveButton ? 0 : 1;
		GoldenPESettings::save();
		this->minecraft->_reloadInput();
		this->refreshTexts();
	} else if(button == this->naturalToggle) {
		GoldenPESettings::naturalSteves = GoldenPESettings::naturalSteves ? 0 : 1;
		GoldenPESettings::save();
		this->refreshTexts();
		this->setupPositions();
	}
}
//Events of the text box (the same way the Create World screen does it)
void GoldenPEFeaturesScreen::setTextboxText(const std::string& text) {
	if(this->steveAmountVisible() && this->steveAmount->suppressOtherGUI()) {
		this->steveAmount->setText(text);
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
void GoldenPEFeaturesScreen::followFinger() {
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
void GoldenPEFeaturesScreen::endDrag() {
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
void GoldenPEFeaturesScreen::stepScroll() {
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
void GoldenPEFeaturesScreen::showScroll() {
	int32_t y = (int32_t)floorf(this->scrollPos + 0.5f);
	if(y != this->scrollY) {
		this->scrollY = y;
		this->setupPositions();
	}
}
void GoldenPEFeaturesScreen::mouseClicked(int32_t x, int32_t y, int32_t button) {
	if(this->steveAmountVisible()) {
		if(this->steveAmount->suppressOtherGUI()) {
			this->steveAmount->focusuedMouseClicked(this->minecraft, x, y, button);
			return;
		}
		this->steveAmount->mouseClicked(this->minecraft, x, y, button);
	}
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
void GoldenPEFeaturesScreen::mouseReleased(int32_t x, int32_t y, int32_t button) {
	if(this->steveAmountVisible()) {
		if(this->steveAmount->suppressOtherGUI()) {
			this->steveAmount->focusuedMouseReleased(this->minecraft, x, y, button);
			return;
		}
		this->steveAmount->mouseReleased(this->minecraft, x, y, button);
	}
	if(button == 1) {
		bool_t wasScroll = this->dragging && this->dragMoved;
		if(this->dragging) this->endDrag();
		if(wasScroll) return;
	}
	if(y < this->header->height && !this->backButton->isInside(x, y)) return;
	Screen::mouseReleased(x, y, button);
}
void GoldenPEFeaturesScreen::keyPressed(int32_t key) {
	if(this->steveAmountVisible()) {
		this->steveAmount->keyPressed(this->minecraft, key);
		if(this->steveAmount->suppressOtherGUI()) return;
	}
	Screen::keyPressed(key);
}
void GoldenPEFeaturesScreen::keyboardNewChar(const std::string& ch, bool_t a3) {
	if(this->steveAmountVisible()) {
		if(this->steveAmount->suppressOtherGUI()) {
			this->steveAmount->keyboardNewChar(this->minecraft, ch, a3);
			return;
		}
		this->steveAmount->keyboardNewChar(this->minecraft, ch, a3);
	}
	Screen::keyboardNewChar(ch, a3);
}
