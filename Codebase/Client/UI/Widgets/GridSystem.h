#include "graphics.h"
#include "Events.h"

//Has to always be one more than GRID_X and GRID_Y enums
#define BLOCK_AMOUNT 21

// For positioning and scaling of objects depending on screen size category, may or may not be needed.
enum class SCREEN_CATEGORY
{
	SMALL,		// screen.x <= 720px
	MEDIUM,		// screen.x > 720px && screen.x < 2560px	// example: 1920px
	LARGE		// screen.x => 2560px
};


// How a widget should behave when the screen size changes.
enum class GRID_MODE
{
	RELATIVE_GRID,		// widget will scale with the screen.
	POSITION_GRID,		// widget has a position that will readjust with the screen, but the widget size is in pixels.
	ABSOLUTE_GRID		// widget has a locked position in pixels, and does not consider the screen size.
};

// Where the widget is positioned on the screen, this tells us how it should scale when increasing UI size.
enum class GRID_POSITION_TYPE
{
	TOP_LEFT,
	TOP_RIGHT,
	BOTTOM_LEFT,
	BOTTOM_RIGHT,
	CENTER,
	TOP,
	BOTTOM,
	NONE
};

enum class GRID_X
{
	XMIN,
	X1, X2, X3, X4, X5,
	X6, X7, X8, X9, X10,
	X11, X12, X13, X14, X15,
	X16, X17, X18, X19, X20,
	XMAX,
	XNONE
};


enum class GRID_Y
{
	YMIN,
	Y1, Y2, Y3, Y4, Y5,
	Y6, Y7, Y8, Y9, Y10,
	Y11, Y12, Y13, Y14, Y15,
	Y16, Y17, Y18, Y19, Y20,
	YMAX,
	YNONE
};

// So to position anything in the gridsystem it is mainly important what constructor is used,
// As each constructor is designed for different grid positions. For example, if you want something to be placed on the top-left use the top-left constructor.
// If you where to use any other constructor the widget would then have unexpected behavoir when changing screen size and scaling UI.

// When it comes to picking what GRID_X and GRID_Y coordinate they will always start at the same corner as the position type 
// (top-left means 0.0 is in top-left, top-right means 0.0 is in top-right, and so on)
// 
// The only exceptions to this is top, center and bottom where the coordinate system starts in top left of each square pictured bellow.

// 	_____________________________________________________________________
//	|				|				TOP					|				|
//	|				|___________________________________|				|	
//	|	TOP-LEFT	|									|	TOP-RIGHT	|
//	|				|									|				|
//	|				|									|				|
//	|_______________|				CENTER				|_______________|
//	|				|									|				|
//	|				|									|				|
//	|				|									|				|
//	|	BOTTOM LEFT	|___________________________________| BOTTOM-RIGHT	|
//	|				|				BOTTOM				|				|
//	|_______________|___________________________________|_______________|

struct RelativePosition 
{
	GRID_X m_x;
	GRID_Y m_y;
};

struct AbsolutePosition 
{
	float m_left;
	float m_right;
	float m_top;
	float m_bottom;
	float m_width;
	float m_height;
};

// To hell with it, I'm just remaking all of it
class GridSystem : EventListener
{
private:
	GRID_POSITION_TYPE m_gridSystemType;
	SCREEN_CATEGORY m_screenSize;
	float m_windowWidth;
	float m_windowHeight;
	float m_gridSize;

	D2D1_POINT_2F m_origo;
	void onEvent(const Event* e) override;
	D2D1_POINT_2F calculateOrigo() const;
	SCREEN_CATEGORY calculateScreenCategory() const;
public:
	GridSystem(GRID_POSITION_TYPE positionType = GRID_POSITION_TYPE::NONE);
	virtual ~GridSystem() = default;

	void changeGridSystemType(GRID_POSITION_TYPE gridSystemType);
	AbsolutePosition getPosition(RelativePosition position, GRID_POSITION_TYPE positionType);
};

// This is the class every widget will need to use to be positioned correctly on the screen.
// Since it communcicates with Gridsystem it will manage what to do when screen or UI size changes.

class GridPosition
{
private:
	GridSystem m_gridSystem;
	GRID_POSITION_TYPE m_positionType;
	RelativePosition m_relativePosition;
	AbsolutePosition m_absolutePosition;
	AbsolutePosition m_originalPosition;

	bool checkIfPercentageChange() const;
	bool checkIfLeftSideShouldScale() const;
	bool checkIfRightSideShouldScale() const;
	bool checkIfTopSideShouldScale() const;
	bool checkIfBottomSideShouldScale() const;
	float calculateWidth(AbsolutePosition position);
	float calculateHeight(AbsolutePosition position);
public:
	GridPosition(GRID_X x, GRID_Y y, float width, float height, GRID_POSITION_TYPE positionType);
	virtual ~GridPosition() = default;

	void scaleWidget(float percentage);

	AbsolutePosition getAbsolutePosition();
	RelativePosition getRelativePosition();
	GRID_POSITION_TYPE getGridPositionType();
	
	void changeGridPositionType(GRID_POSITION_TYPE positionType);
};


// This is the grid position class, it purpose is to handle all the differeant variations which exsist when it comes to positioning of UI.
//class GridPosition : EventListener
//{
//private:
//	std::map<GRID_X, float> m_gridSystemMapX;
//	std::map<GRID_Y, float> m_gridSystemMapY;
//	float m_gridBlockAmount;
//	GRID_MODE m_gridMode;
//	float m_xUnitSize = 25.0f;
//	float m_yUnitSize = 25.0f;
//
//
//
//	void createGridSystem();
//
//	float calculateWidth();
//	float calculateHeight();
//	D2D1_RECT_F calculateRelativeGridSize();
//	D2D1_RECT_F calculatePositionGridSize();
//	D2D1_RECT_F calculateAbsoluteGridSize();
//
//	void onEvent(const Event* e) override;
//	SCREEN_CATEGORY calculateScreenCategory() const;
//public:
//	GridPosition(GRID_X left = GRID_X::XMIN, GRID_X right = GRID_X::XMAX, GRID_Y top = GRID_Y::YMIN, GRID_Y bottom = GRID_Y::YMAX);			//RELATIVE_GRID, ANY POSITION
//	GridPosition(GRID_X left, float right, GRID_Y top, float bottom);																		//POSITION_GRID, TOP_LEFT
//	GridPosition(float left, GRID_X right, GRID_Y top, float bottom);																		//POSITION_GRID, TOP_RIGHT
//	GridPosition(GRID_X left, float right, float top, GRID_Y bottom);																		//POSITION_GRID, BOTTOM_LEFT
//	GridPosition(float left, GRID_X right, float top, GRID_Y bottom);																		//POSITION_GRID, BOTTOM_RIGHT
//	GridPosition(float left, float right, float bottom, GRID_X xPosition, GRID_Y yPosition);												//POSITION_GRID, TOP
//	GridPosition(GRID_X xPosition, GRID_Y yPosition, float left, float right, float top, float bottom);										//POSITION_GRID, CENTER
//	GridPosition(GRID_X xPosition, GRID_Y yPosition, float left, float right, float top);													//POSITION_GRID, BOTTOM
//	GridPosition(float left, float right, float top, float bottom);																			//ABSOLUTE_GRID, NONE
//	virtual ~GridPosition() = default;
//
//	void scaleWidget(float percentage);
//
//	AbsolutePosition getOriginalSize();
//	AbsolutePosition getAbsolute();
//	RelativePosition getRelative();
//
//	void changeAbsolutePosition(float left, float right, float top, float bottom);
//	void changeGridPositionType(GRID_POSITION_TYPE positionType);
//	void updateSize(float left, float right, float top, float bottom);
//
//	GRID_POSITION_TYPE getGridPositionType();
//	D2D1_RECT_F getPosition();
//	float getXUnitSize();
//	float getYUnitSize();
//};