#pragma once
#include <_types.h>
#include <gui/Screen.hpp>
#include <rendering/TexturePack.hpp>
#include <Timer.hpp>

struct NinePatchLayer;
struct Label;

//"Textures" screen, opened from the Textures button of the GoldenPE Features screen.
//There is one button for every block that has a version besides MCPE 0.8.1, with the name of the block above it (a grid of four
//columns, or three when the names of the versions do not fit in four). Every press of a button changes the version of its block:
//MCPE 0.8.1, then the others, then MCPE 0.8.1 again.
//While it is open the music of the screen (sound/goldenpe/textures_screen/complex) plays in loop.
//The blocks do not fit in the screen, so it scrolls up and down with a drag of the finger, the same way as the GoldenPE Features screen
//(its panel and its content, everything but the header). When the finger is lifted the content keeps moving and slows down.
struct TexturesScreen : Screen{
	enum {
		LABEL_HEIGHT = 10,
		BUTTON_HEIGHT = 22,
		ROW_GAP = 8,
		ID_BACK = 1,
		ID_BLOCK = 10		//the button of block i has the id ID_BLOCK + i
	};
	Button* header;
	Button* backButton;
	Button* blockButtons[TEXTURE_BLOCK_COUNT];
	Label* blockLabels[TEXTURE_BLOCK_COUNT];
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

	TexturesScreen();
	void closeScreen();
	void refreshTexts();
	void rebuildButtonList();
	void applyTextureChange();
	int32_t layoutContent();
	int32_t columnCount(int32_t width);
	void followFinger();
	void endDrag();
	void stepScroll();
	void showScroll();

	virtual ~TexturesScreen();
	virtual void render(int32_t, int32_t, float);
	virtual void init();
	virtual void setupPositions();
	virtual void removed();
	virtual bool_t handleBackEvent(bool_t);
	virtual void buttonClicked(Button*);
	virtual void mouseClicked(int32_t, int32_t, int32_t);
	virtual void mouseReleased(int32_t, int32_t, int32_t);
};
