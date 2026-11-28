#pragma once
#include <_types.h>
#include <gui/Screen.hpp>
#include <Timer.hpp>
#include <string>

struct NinePatchLayer;
struct Label;
struct TextBox;

//"GoldenPE Features" screen, opened from the button that is next to the settings one in the main menu.
//While it is open the music of the screen (sound/goldenpe/goldenpe_features_screen/menu_options) plays in loop.
//The screen (its panel and its content, everything but the header) scrolls up and down with a drag of the finger.
//When the finger is lifted the content keeps moving and slows down: the same slider as the Options pane (Controls).
struct GoldenPEFeaturesScreen : Screen{
	enum {
		ROW_HEIGHT = 26,
		SUB_HEIGHT = 22,
		TEXT_BOX_HEIGHT = 20
	};
	Button* header;
	Button* backButton;
	Button* texLeft;			//[<] [texture pack] [>]
	Button* texRight;
	Button* texName;
	Button* oakButton;			//only with the Pre-Classic textures: the version of the texture of every block
	Button* cobblestoneButton;
	Button* grassButton;
	Button* mossyButton;
	Button* steveToggle;		//"Steves" part 0: the mob on / off
	Button* naturalToggle;		//"Steves" part 1: natural spawn on / off
	Button* steveButtonToggle;	//"Steves" part 2: the button of the player screen that spawns a Steve, on / off
	TextBox* steveAmount;		//"Steves" part 3: the maximum of Steves (10 - 100), only with the natural spawn on
	Label* texTitle;
	Label* stevesTitle;
	Label* oakLabel;
	Label* cobblestoneLabel;
	Label* grassLabel;
	Label* mossyLabel;
	NinePatchLayer* panel;
	int32_t panelY;
	int32_t scrollY;			//how far the content is scrolled, in GUI units (scrollPos rounded)
	int32_t maxScroll;
	bool_t dragging;			//the finger pressed the content and can scroll it
	bool_t dragMoved;			//it moved: a scroll, not a press
	int32_t dragStartX, dragStartY;
	float dragStartScroll;
	int32_t dragStartMs;		//when the press started
	int32_t dragLastMs;			//when the finger last moved the content
	//The slider, as the Options pane: the finger is read every frame and the inertia moves the content every frame
	float scrollPos;			//the scroll before it is rounded. It can go past the top or the bottom: the bounce brings it back
	float scrollSpeed;			//the inertia: how far the content moves in one step
	Timer scrollTimer;			//the steps of the inertia: 60 per second, like the Options pane

	GoldenPEFeaturesScreen();
	void closeScreen();
	void refreshTexts();
	void rebuildButtonList();
	void applyTextureChange(bool_t atlasChanged);
	void validateSteveAmount();
	bool_t preClassicSelected();
	bool_t steveAmountVisible();
	int32_t layoutContent();
	void followFinger();
	void endDrag();
	void stepScroll();
	void showScroll();

	virtual ~GoldenPEFeaturesScreen();
	virtual void render(int32_t, int32_t, float);
	virtual void init();
	virtual void setupPositions();
	virtual void tick();
	virtual void removed();
	virtual bool_t handleBackEvent(bool_t);
	virtual void buttonClicked(Button*);
	virtual void setTextboxText(const std::string&);
	virtual void mouseClicked(int32_t, int32_t, int32_t);
	virtual void mouseReleased(int32_t, int32_t, int32_t);
	virtual void keyPressed(int32_t);
	virtual void keyboardNewChar(const std::string&, bool_t);
};
