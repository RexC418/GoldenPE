#include <gui/screens/TerrainSettingsScreen.hpp>
#include <Minecraft.hpp>
#include <cpputils.hpp>
#include <gui/NinePatchFactory.hpp>
#include <gui/NinePatchLayer.hpp>
#include <gui/buttons/TerrainSelectorButton.hpp>
#include <gui/buttons/Touch_TButton.hpp>
#include <gui/buttons/Touch_THeader.hpp>
#include <gui/elements/Label.hpp>
#include <gui/screens/CreateWorldScreen.hpp>
#include <level/gen/TerrainGenerator.hpp>
#include <rendering/Font.hpp>
#include <rendering/Tesselator.hpp>
#include <util/IntRectangle.hpp>

CreateWorldScreenState TerrainSettingsScreen::pendingCreateWorldState;

TerrainSettingsScreen::TerrainSettingsScreen(CreateWorldScreenType type, const MCOServerListItem& item)
	: Screen() {
	this->header = 0;
	this->backButton = 0;
	this->leftButton = 0;
	this->rightButton = 0;
	this->nameButton = 0;
	this->sizeButton = 0;
	this->titleLabel = 0;
	this->panel = 0;
	this->panelY = 0;
	this->createWorldType = type;
	this->createWorldItem = item;
}
TerrainSettingsScreen::~TerrainSettingsScreen() {
	safeRemove<Button>(this->header);
	safeRemove<Button>(this->backButton);
	safeRemove<Button>(this->leftButton);
	safeRemove<Button>(this->rightButton);
	safeRemove<Button>(this->nameButton);
	safeRemove<Button>(this->sizeButton);
	safeRemove<Label>(this->titleLabel);
	safeRemove<NinePatchLayer>(this->panel);
}
void TerrainSettingsScreen::closeScreen() {
	//Back to the Create World screen, which restores what was typed in it
	this->minecraft->setScreen(new CreateWorldScreen(this->createWorldType, this->createWorldItem));
}
//The size sub-button is only there with the generators that have a size option (Classic 0.0.13a, Classic 0.0.14a_08, Classic 0.0.15a and Classic 0.0.19a)
bool_t TerrainSettingsScreen::sizeOptionVisible() {
	return TerrainGenerator::hasSizeOption(TerrainGenerator::getSelectedType());
}
//The text of the sub-button is the size that the next world will have
void TerrainSettingsScreen::refreshSizeButton() {
	this->sizeButton->setMsg(std::string(TerrainGenerator::getSizeName(TerrainGenerator::getSelectedSize())));
}
//The buttons that are on the screen, in the order they are drawn: the header first, then the selector and its sub-button
void TerrainSettingsScreen::rebuildButtonList() {
	this->buttons.clear();
	this->field_2C.clear();
	this->buttons.push_back(this->header);
	this->buttons.push_back(this->backButton);
	this->buttons.push_back(this->leftButton);
	this->buttons.push_back(this->nameButton);
	this->buttons.push_back(this->rightButton);
	this->field_2C.push_back(this->backButton);
	this->field_2C.push_back(this->leftButton);
	this->field_2C.push_back(this->rightButton);
	if(this->sizeOptionVisible()) {
		this->buttons.push_back(this->sizeButton);
		this->field_2C.push_back(this->sizeButton);
	}
}
void TerrainSettingsScreen::changeGenerator(int32_t direction) {
	//With only one generator there is nothing to switch to, so the buttons do nothing
	if(TerrainGenerator::getSelectableCount() <= 1) return;
	TerrainGenerator::setSelectedIndex(TerrainGenerator::getSelectedIndex() + direction);
	this->nameButton->setMsg(TerrainGenerator::getVersionName(TerrainGenerator::getSelectedType()));
	//The size sub-button appears or disappears with the generator, so the list and the panel change with it
	this->rebuildButtonList();
	this->refreshSizeButton();
	this->setupPositions();
}
void TerrainSettingsScreen::init() {
	this->header = new Touch::THeader(0, "Terrain Settings");

	this->backButton = new Touch::TButton(1, "Back", 0);
	this->backButton->width = 38;
	this->backButton->height = 18;
	((Touch::TButton*)this->backButton)->init(this->minecraft);

	//[ < ][ name of the version ][ > ]: three original buttons one next to the other
	this->leftButton = new TerrainSelectorArrowButton(2, 0);
	this->rightButton = new TerrainSelectorArrowButton(3, 1);
	this->nameButton = new TerrainSelectorNameButton(4, TerrainGenerator::getVersionName(TerrainGenerator::getSelectedType()));
	((Touch::TButton*)this->leftButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, SELECTOR_HEIGHT, SELECTOR_HEIGHT);
	((Touch::TButton*)this->rightButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, SELECTOR_HEIGHT, SELECTOR_HEIGHT);
	((Touch::TButton*)this->nameButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 100, SELECTOR_HEIGHT);

	//Under the selector, the same style as the sub-buttons of GoldenPE Features. Its size is set in setupPositions()
	this->sizeButton = new Touch::TButton(5, "", 0);
	((Touch::TButton*)this->sizeButton)->init(this->minecraft, "gui/spritesheet.png", {8, 32, 8, 8}, {0, 32, 8, 8}, 2, 2, 100, SUB_HEIGHT);
	this->refreshSizeButton();

	this->titleLabel = new Label("Terrain Generation", this->minecraft, -1, 0, 0, 0, 1);

	NinePatchFactory factory(this->minecraft->texturesPtr, "gui/spritesheet.png");
	this->panel = factory.createSymmetrical({34, 43, 14, 14}, 3, 3, 32, 32);

	this->rebuildButtonList();
}
void TerrainSettingsScreen::setupPositions() {
	this->backButton->posX = 4;
	this->backButton->posY = 4;
	this->header->posX = 0;
	this->header->posY = 0;
	this->header->width = this->width;
	this->header->height = this->backButton->height + 8;

	int32_t nameWidth = this->width / 3;
	if(nameWidth < 90) nameWidth = 90;
	if(nameWidth > 140) nameWidth = 140;
	//The name of the version is never cut: the middle part grows to fit the text (6 pixels of space on each side), as long as the
	//three parts still fit on the screen. The names of the other versions fit in the 90 to 140 pixels above.
	if(this->minecraft && this->minecraft->font) {
		int32_t textWidth = this->minecraft->font->width(TerrainGenerator::getVersionName(TerrainGenerator::getSelectedType())) + 12;
		if(nameWidth < textWidth) nameWidth = textWidth;
		if(nameWidth > this->width - 2 * SELECTOR_HEIGHT - 8) nameWidth = this->width - 2 * SELECTOR_HEIGHT - 8;
	}
	this->leftButton->width = SELECTOR_HEIGHT;
	this->rightButton->width = SELECTOR_HEIGHT;
	this->nameButton->width = nameWidth;

	int32_t panelTop = this->header->height + 8;
	this->titleLabel->posY = panelTop + 10;
	this->titleLabel->posX = this->width / 2 - this->titleLabel->width / 2;

	//The three parts are one next to the other, with no gap, and centered
	int32_t selectorWidth = SELECTOR_HEIGHT + nameWidth + SELECTOR_HEIGHT;
	int32_t selectorX = this->width / 2 - selectorWidth / 2;
	int32_t selectorY = this->titleLabel->posY + 14;
	this->leftButton->posX = selectorX;
	this->nameButton->posX = selectorX + SELECTOR_HEIGHT;
	this->rightButton->posX = selectorX + SELECTOR_HEIGHT + nameWidth;
	this->leftButton->posY = selectorY;
	this->nameButton->posY = selectorY;
	this->rightButton->posY = selectorY;
	this->leftButton->height = SELECTOR_HEIGHT;
	this->nameButton->height = SELECTOR_HEIGHT;
	this->rightButton->height = SELECTOR_HEIGHT;

	int32_t bottom = selectorY + SELECTOR_HEIGHT;
	if(this->sizeOptionVisible()) {
		//Under the selector, as wide as it, and the panel grows to include it
		this->sizeButton->posX = selectorX;
		this->sizeButton->posY = bottom + SUB_GAP;
		this->sizeButton->width = selectorWidth;
		this->sizeButton->height = SUB_HEIGHT;
		bottom = this->sizeButton->posY + SUB_HEIGHT;
	}

	this->panelY = panelTop;
	this->panel->setSize((float)this->width - 10.0f, (float)(bottom + 10 - panelTop));
}
void TerrainSettingsScreen::render(int32_t x, int32_t y, float partialTicks) {
	this->renderMenuBackground(partialTicks);
	this->panel->draw(Tesselator::instance, 5.0f, (float)this->panelY);
	this->titleLabel->render(this->minecraft, x, y);
	Screen::render(x, y, partialTicks);
}
bool_t TerrainSettingsScreen::handleBackEvent(bool_t a2) {
	if(!a2) {
		this->closeScreen();
	}
	return 1;
}
void TerrainSettingsScreen::buttonClicked(Button* button) {
	if(button == this->backButton) {
		this->closeScreen();
	} else if(button == this->leftButton) {
		this->changeGenerator(-1);
	} else if(button == this->rightButton) {
		this->changeGenerator(1);
	} else if(button == this->sizeButton) {
		TerrainGenerator::cycleSelectedSize();
		this->refreshSizeButton();
	}
}
