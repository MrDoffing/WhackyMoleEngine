#pragma once
#include "Events.h"
#include "ErrorLogger.h"
#include "graphics.h"
#include "IOHandler.h"
#include "GridPosition.h"

// This is the starting class for all widgets used for the UI.
// It's purpose is the be the commmon ground between all widgets, preventing code repetition.
// If a new widget class had to be created it would have to be based on this class.
class UIComponent : EventListener 
{
protected:
	// To do any type of drawing we need a brush object and a position
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush;
	float m_currentScale;
	GridPosition m_gridPosition;

	// For setting and editing the color of the created objects
	void createBrush(UINT32 hexColor, float opacity);
	void updateBrush(UINT32 hexColor, float opacity);

	void onEvent(const Event* e) override;
public:
	UIComponent() noexcept;
	virtual ~UIComponent() = default;
	void renderGridSystem();

	virtual void scale() = 0;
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
	WidgetColor(Color baseColor = Color(), Color hoverColor = Color(), Color clickColor = Color()) noexcept;
	virtual ~WidgetColor() = default;

	void setBaseColor(Color baseColor);
	void setHoverColor(Color hoverColor);
	void setClickColor(Color clickColor);

	Color getBaseColor();
	Color getHoverColor();
	Color getClickColor();
};

