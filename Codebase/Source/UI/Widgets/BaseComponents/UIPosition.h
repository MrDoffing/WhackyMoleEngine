#pragma once
#include "UIRect.h"

// - - - - - INFO - - - - - -
// This is the class every widget will need to use to be positioned correctly on the screen.
// also contains functions for width, height, center and more
class UIPosition {
private:
	float m_left;
	float m_right;
	float m_top;
	float m_bottom;
	float m_width;
	float m_height;
	float2 m_center;
	float2 m_position;
	HorAlign m_horiAlign;
	VerAlign m_verAlign;

	void calculateUIPosition();
	float calculateWidth();
	float calculateHeight();
	float2 calculateCenter();

public:
	UIPosition(float2 position = float2(0.0f, 0.0f), float2 size = float2(100.0f, 100.0f), HorAlign horAlign = HorAlign::Center, VerAlign verAlign = VerAlign::Center);
	UIPosition(float left, float top, float right, float bottom);
	UIPosition(const D2D1_RECT_F& rect);
	virtual ~UIPosition() = default;

	void scaleWidget(float percentage);

	UIRect getRect() const;
	float2 getPosition() const;
	float2 getPosition(HorAlign horAlign, VerAlign verAlign) const;
	HorAlign getHorizontalAlignment() const;
	VerAlign getVerticalAlignment() const;
	float2 getSize() const;
	float2 getCenter() const;
	float getWidth() const;
	float getHeight() const;
	float getLeftEdge() const;
	float getRightEdge() const;
	float getTopEdge() const;
	float getBottomEdge() const;

	void setPosition(float2 position);
	void setSize(float2 size);
	void setAlignment(HorAlign horAlign, VerAlign verAlign);
};