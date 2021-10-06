#pragma once
#include "Events.h"
#include "ErrorLogger.h"
#include "graphics.h"
#include "IOHandler.h"


// For positioning of objects depending on screen size category,
// May or may not be needed depending on how scaling will look.
enum class SCREEN_CATEGORY
{
	SMALL,		// screen.x <= 720px
	MEDIUM,		// screen.x > 720px && screen.x < 2560px	// example: 1920px
	LARGE		// screen.x => 2560px
};


enum class GRID_MODE
{
	RELATIVE_GRID,		// widget will scale with the screen.
	POSITION_GRID,		// widget has a position that will readjust with the screen, but the widget size is in pixels.
	ABSOLUTE_GRID		// widget has a locked position in pixels, and does not consider the screen size.
};

enum class GRID_X
{
	XMIN, 
	X1, X2, X3, X4, X5, 
	X6, X7, X8, X9, X10,
	X11, X12, X13, X14, X15, 
	X16, X17, X18, X19, X20, 
	XMAX
};


enum class GRID_Y
{
	YMIN,
	Y1, Y2, Y3, Y4, Y5,
	Y6, Y7, Y8, Y9, Y10,
	Y11, Y12, Y13, Y14, Y15,
	Y16, Y17, Y18, Y19, Y20,
	YMAX
};

struct GridPosition
{
	GRID_MODE m_gridMode;
	GRID_X m_leftRelative;
	GRID_X m_rightRelative;
	GRID_Y m_topRelative;
	GRID_Y m_bottomRelative;
	float m_leftAbsolute;
	float m_rightAbsolute;
	float m_topAbsolute;
	float m_bottomAbsolute;

	GridPosition(GRID_X left = GRID_X::XMIN, GRID_X right = GRID_X::XMAX, GRID_Y top = GRID_Y::YMIN, GRID_Y bottom = GRID_Y::YMAX)
	{
		m_leftRelative = left;
		m_rightRelative = right;
		m_topRelative = top;
		m_bottomRelative = bottom;
	}
};

// This is the starting class for all widgets used for the UI.
// It's purpose is the be the commmon ground between all widgets, preventing code repetition.
// If a new widget class had to be created it would have to be based on this class.
class UIComponent : EventListener 
{
protected:
	// To do any type of drawing we need a brush object
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush;

	std::map<GRID_X, float> m_gridSystemMapX;
	std::map<GRID_Y, float> m_gridSystemMapY;

	// For the gridSystem and scaling of UI
	SCREEN_CATEGORY m_screenSize;
	float m_gridBlockAmount;
	float m_xUnitSize;
	float m_yUnitSize;

	// General information all UI components will need
	float m_windowWidth;
	float m_windowHeight;

	// For setting and editing the color of the created objects
	void createBrush(UINT32 hexColor, float opacity);
	void updateBrush(UINT32 hexColor, float opacity);

	void createGridSystem();
	D2D1_RECT_F calculateGridPosition(GridPosition gridPosition) const;
	SCREEN_CATEGORY calculateScreenCategory() const;

	void onEvent(const Event* e) override;
public:
	UIComponent() noexcept;
	virtual ~UIComponent() = default;
	void renderGridSystem();

	virtual void update() = 0;
	virtual void render() = 0;
};

// In majority of the objects there will exist a base color, hover color and click color. 
// To make widgets less cluttered these classes and struct will manage all of the color storage.
struct Color
{
	UINT32 m_color;
	float m_opacity;
	Color(UINT32 color = 0xffffff, float opacity = 0.25f)
	{
		m_color = color;
		m_opacity = opacity;
	}
};

class WidgetColor
{
private:
	Color m_base;
	Color m_hover;
	Color m_click;
public:
	WidgetColor(Color baseColor, Color hoverColor, Color clickColor) noexcept;
	virtual ~WidgetColor() = default;

	void setBaseColor(Color baseColor);
	void setHoverColor(Color hoverColor);
	void setClickColor(Color clickColor);

	Color getBaseColor();
	Color getHoverColor();
	Color getClickColor();
};

