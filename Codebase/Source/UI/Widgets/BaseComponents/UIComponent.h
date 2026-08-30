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
	bool m_visibility = true;
	// the "root parent" has no parent of their own. This they are supposed to have their positions adjusted when the screen size changes. 
	// Note: in some subclasses, position needs to be set with "setTranslation", not UIPosition in constructor
	bool m_dynamicScaling = false;	//So we still support matrix scaling with root parent
	bool m_controllerSelected = false;
	bool m_stickInUse = false;
	bool m_isRootParent = false;
	UIComponent* m_selectedNeighbour = nullptr;
protected:
	// All direct2D objects can also be manipulated using matrixes, same as direct3D!
	// The UIPosition does not take these matrixes into consideration, instead the matrixes get applied on top of what the UIPosition says.
	// For example, let's say you use the UIPosition to position something on the top right, 
	// if you then use the translation matrix, it will then consider the top right positon as (0,0) and apply translation from there!
	UIPosition m_UIPosition;
	// To do any type of drawing we need a brush object and a position
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush;
	Microsoft::WRL::ComPtr<ID2D1RectangleGeometry> m_transformedWidget;
	D2D1_RECT_F m_hitbox;

	// For UI scaling using the slider,
	// We have matrix scaling as well, but it does not offer as much control over which direction to scale while keeping resolution and general size.
	// So I went with the more manual process, it is still very much possible to scale with matrix still for animations and what not.
	float m_localScale = 1.0f;
	float m_customScale = 1.0f;
	float m_globalScale = 1.0f;

	// For setting and editing the color of the created objects
	void createBrush(UINT32 hexColor, float opacity);
	void setBrush(UINT32 hexColor, float opacity);
	void setBrush(Color color);
	void createHitBox();

	// Events for settings or when screen resolution changes
	virtual void refreshUI() {};
	virtual void draw(const D2D1::Matrix3x2F& transform) {};
	virtual void _update(float dt) {};
	void onEvent(const Event* e) override;

public:
	UIComponent() noexcept;
	virtual ~UIComponent() = default;

	UIRect getBoundingRect() const;
	UIRect calcBoundingRectOfChildren() const;

	float getGlobalScale() const;
	void setDynamicScaling(bool dynamic = true);
	void setIsRootParent(bool parent = true);
	void setVisibility(bool visible);
	bool isVisible() const;

	void checkControllerSelection();
	void setControllerSelected(bool selected);
	bool isControllerSelected() const;
	virtual bool checkMouseIntersection();
	float2 getRelativeMousePosition() const;

	//Positon functions
	void setUIPosition(UIPosition position);
	UIPosition getUIPosition() const;

	virtual void render(const D2D1::Matrix3x2F& parent = D2D1::Matrix3x2F::Identity());

	void update(float dt);
};