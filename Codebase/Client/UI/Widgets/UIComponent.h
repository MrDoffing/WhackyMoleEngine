#pragma once
#include "Events.h"
#include "ErrorLogger.h"
#include "graphics.h"
#include "Graphics2D.h"
#include "Graphics2DFactory.h"
#include "IOHandler.h"
#include "GridPosition.h"

// This is the starting class for all widgets used for the UI.
// It's purpose is the be the commmon ground between all widgets, preventing code repetition.
// If a new widget class had to be created it would have to be based on this class.
class UIComponent : EventListener 
{
private:
	D2D1::Matrix3x2F m_rotation;
	float m_angle;

	D2D1::Matrix3x2F m_scale;
	float m_percentage;

	D2D1::Matrix3x2F m_translation;
	float m_x;
	float m_y;
	D2D1::Matrix3x2F m_skew;
	float m_xAngle;
	float m_yAngle;
protected:
	// Enum only used for when widgets want to update thier sub widgets matrix
	enum class MATRIX_TYPE
	{
		ROTATION,
		SCALE,
		TRANSLATION,
		SKEW
	};

	// To do any type of drawing we need a brush object and a position
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush;
	Microsoft::WRL::ComPtr<ID2D1RectangleGeometry> m_transformedWidget;
	D2D1_RECT_F m_hitbox;
	GridPosition m_gridPosition;

	// All direct2D objects can also be manipulated using matrixes, same as direct3D!
	// The gridsystem does not take these matrixes into consideration, instead the matrixes get applied on top of what the gridsystem says.
	// For example, let's say you use the gridsystem to position something on the top right, 
	// if you then use the translation matrix, it will then consider the top right positon as (0,0) and apply translation from there!
	float m_currentScale;
	bool m_transform;

	// For setting and editing the color of the created objects
	void createBrush(UINT32 hexColor, float opacity);
	void setBrush(UINT32 hexColor, float opacity);
	void createHitBox();


	// Events for settings or when screen resolution changes
	virtual void scale() = 0;
	virtual void update() = 0;
	virtual void draw() = 0;
	virtual void setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type);
	void onEvent(const Event* e) override;
public:
	UIComponent() noexcept;
	virtual ~UIComponent() = default;

	// Original positon functions
	void setGridPosition(GridPosition position);
	virtual void setAbsolutePosition(float left, float right, float top, float bottom);
	void setAbsolutePosition(float x, float y);
	void setAbsolutePosition(D2D1_RECT_F position);

	AbsolutePosition getAbsolutePositon();
	D2D1::Matrix3x2F getRotationMatrix();
	D2D1::Matrix3x2F getScaleMatrix();
	D2D1::Matrix3x2F getTranslationMatrix();
	D2D1::Matrix3x2F getSkewMatrix();

	// Matrix functions
	virtual void setTranslation(float x, float y);
	virtual void setRotation(float rotation);
	virtual void setScale(float percentage);
	virtual void setSkew(float angleX, float angleY);
	void setTranslation(D2D1::Matrix3x2F matrix);
	void setRotation(D2D1::Matrix3x2F matrix);
	void setScale(D2D1::Matrix3x2F matrix);
	void setSkew(D2D1::Matrix3x2F matrix);

	virtual void render();
};

// In majority of the objects there will exist a base color, hover color and click color. 
// To make widgets less cluttered these classes and structs will manage all of the color storage.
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

