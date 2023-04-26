#pragma once
#include "UIComponent.h"

class Cursor : public UIComponent
{
private:
	float m_dotSize;
	D2D1_POINT_2F m_position;
	D2D1_ELLIPSE m_mouseCircle;
	Color m_color;
	Color m_clickColor;
	Color m_outline;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Cursor() noexcept;
	virtual ~Cursor() = default;
};