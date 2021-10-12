#pragma once
#include "UIComponent.h"

class Crosshair : public UIComponent
{
private:
	float m_size;
	D2D1_POINT_2F m_screenCenter;
	D2D1_ELLIPSE m_crosshair;
public:
	Crosshair() noexcept;
	virtual ~Crosshair() = default;

	void scale() override;
	void update() override;
	void render() override;
};