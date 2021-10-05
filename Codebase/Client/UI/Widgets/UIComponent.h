#pragma once
#include "Events.h"
#include "ErrorLogger.h"
#include "graphics.h"
#include "IOHandler.h"


// May or may not be used depending on how scaling would work.
enum class SCREEN_CATEGORY
{
	SMALL,		// screen.x <= 720px
	MEDIUM,		// screen.x > 720px && screen.x < 2560px	// example: 1920px
	LARGE		// screen.x => 2560px
};


enum class GRID_X
{
	UNIT_0,			// left most side of the screen
	UNIT_1,
	UNIT_2,
	UNIT_3,
	Unit_4,
	UNIT_5,
	UNIT_6,
	UNIT_7,
	UNIT_8,
	UNIT_9,
	UNIT_10,
	UNIT_11			// right most side of the screen
};


enum class GRID_Y
{
	UNIT_0,			// top most side of the screen
	UNIT_1,
	UNIT_2,
	UNIT_3,
	Unit_4,
	UNIT_5,
	UNIT_6,
	UNIT_7,
	UNIT_8,
	UNIT_9,
	UNIT_10,
	UNIT_11			// bottom most side of the screen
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

