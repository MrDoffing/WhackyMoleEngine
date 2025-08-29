#pragma once
#include "UIRect.h"

// - - - - - INFO - - - - - -
// Screen origio in Direct2D is always top left of the display. 
// 
// 
// This is the class every widget will need to use to be positioned correctly on the screen.
class UIPosition {
private:
	float m_left;
	float m_right;
	float m_top;
	float m_bottom;
	float m_width;
	float m_height;
	float2 m_center;
	float2 m_screenSize;
	float2 m_position;
	HorAlign m_horiAlign;
	VerAlign m_verAlign;

	void calculateUIPosition();
	float calculateWidth();
	float calculateHeight();
	float2 calculateCenter();

public:
	UIPosition(float2 position = float2(0.0f, 0.0f), float2 size = float2(100.0f, 100.0f), HorAlign horAlign = HorAlign::Center, VerAlign verAlign = VerAlign::Center);
	UIPosition(const D2D1_RECT_F& rect);
	virtual ~UIPosition() = default;

	void scaleWidget(float percentage);

	D2D1_RECT_F getRect();
	float2 getPosition();
	float2 getPosition(HorAlign horAlign, VerAlign verAlign);
	HorAlign getHorizontalAlignment();
	VerAlign getVerticalAlignment();
	float2 getSize();
	float getWidth();
	float getHeight();

	void setPosition(float2 position);
	void setSize(float2 size);
	void setAlignment(HorAlign horAlign, VerAlign verAlign);
};