#pragma once
#include "Text.h"
#include "UIComponent.h"

class IconText : public UIComponent
{
private:
	D2D1_RECT_F m_iconPosition;
	D2D1_RECT_F m_textPosition;
	float distance;

	float m_lineSize;
	float m_lineLength;
	float m_linePadding;
	float m_dotSize;
	float m_maxCircleSize;
	float m_currentCircleSize;

	D2D1_POINT_2F m_screenCenter;
	D2D1_ELLIPSE m_crosshairDot;
	D2D1_ELLIPSE m_crosshairCooldownCircle;
	D2D1_ELLIPSE m_crosshairCircle;

	Color m_circleColor;
	Color m_lineColor;
	bool m_canReach;

	void scale() override;
	void update() override;
public:
	IconText(GridPosition position = GridPosition(), std::shared_ptr<TextFormat> format = std::make_shared<TextFormat>()) noexcept;
	virtual ~IconText() = default;

	void flipIconAndTextPosition();
	void setDistanceBetweenIconText(float distance);

	void render() override;
};