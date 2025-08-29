#pragma once
#include "Events.h"
#include "ErrorLogger.h"
#include "graphics.h"
#include "Graphics2D.h"
#include "Graphics2DFactory.h"
#include "IOHandler.h"
#include "UIPosition.h"
#include "Color.h"
#include "UINode.h"

// This is the starting class for all widgets used for the UI.
// It's purpose is the be the commmon ground between all widgets, preventing code repetition.
// If a new widget class had to be created it would have to be based on this class.
class UIComponent : public UINode, public EventListener 
{
private:
	// For positioning and scaling of objects depending on screen size category, may or may not be needed.
	enum class SCREEN_CATEGORY
	{
		SMALL,		// screen.x <= 720px
		MEDIUM,		// screen.x > 720px && screen.x < 2560px	// example: 1920px
		LARGE		// screen.x => 2560px
	};

	bool m_visibility = true;

	float m_percentage;
	// the "root parent" has no parent of their own. This they are supposed to have their positions adjusted when the screen size changes. 
	// Note: in some subclasses, position needs to be set with "setTranslation", not gridposition in constructor
	bool m_isRootParent = false;		
protected:
	// To do any type of drawing we need a brush object and a position
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush;
	Microsoft::WRL::ComPtr<ID2D1RectangleGeometry> m_transformedWidget;
	D2D1_RECT_F m_hitbox;
	UIPosition m_UIPosition;

	// All direct2D objects can also be manipulated using matrixes, same as direct3D!
	// The gridsystem does not take these matrixes into consideration, instead the matrixes get applied on top of what the gridsystem says.
	// For example, let's say you use the gridsystem to position something on the top right, 
	// if you then use the translation matrix, it will then consider the top right positon as (0,0) and apply translation from there!
	float m_currentScale;

	// For setting and editing the color of the created objects
	void createBrush(UINT32 hexColor, float opacity);
	void setBrush(UINT32 hexColor, float opacity);
	void setBrush(Color color);
	void createHitBox();

	// Events for settings or when screen resolution changes
	virtual void scale() {};
	virtual void update() {};
	virtual void draw(const D2D1::Matrix3x2F& transform) {};
	virtual void onRectChange(const D2D1_RECT_F& rect) {}
	void onEvent(const Event* e) override;

public:
	UIComponent() noexcept;
	virtual ~UIComponent() = default;

	void setIsRootParent(bool parent = true);
	void setVisibility(bool visible);
	bool isVisible() const;

	virtual bool checkMouseIntersection();

	float2 getRelativeMousePosition() const;
	D2D1_RECT_F getLocalRect();

	// Original positon functions
	void setUIPosition(UIPosition position);
	virtual void setAbsolutePosition(float left, float right, float top, float bottom);
	void setAbsolutePosition(float x, float y);
	void setAbsolutePosition(D2D1_RECT_F position);

	AbsolutePosition getAbsolutePositon();

	virtual void render(const D2D1::Matrix3x2F& parent = D2D1::Matrix3x2F::Identity());
};