#pragma once
#include "Widgets/UIComponent.h"

class MouseIcon : public UIComponent
{
private:
	float m_dotSize;
	D2D1_POINT_2F m_position;
	D2D1_ELLIPSE m_mouseCircle;
	Color m_color;

	void scale() override;
public:
	MouseIcon() noexcept;
	virtual ~MouseIcon() = default;

	void update() override;
	void render() override;
};