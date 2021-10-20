#pragma once
#include "UIComponent.h"

class Crosshair : public UIComponent
{
private:
	float m_lineSize;
	float m_linePadding;
	float m_dotSize;
	float m_maxCircleSize;
	float m_currentCircleSize;

	D2D1_POINT_2F m_screenCenter;
	D2D1_ELLIPSE m_crosshairDot;
	D2D1_ELLIPSE m_crosshairCooldownCircle;
	D2D1_ELLIPSE m_crosshairCircle;

	Color m_color;
	bool m_canReach;
public:
	Crosshair() noexcept;
	virtual ~Crosshair() = default;

	void showCanReachFeedback(bool reach);
	void updateFeedback(float percentage);

	void scale() override;
	void update() override;
	void render() override;
};