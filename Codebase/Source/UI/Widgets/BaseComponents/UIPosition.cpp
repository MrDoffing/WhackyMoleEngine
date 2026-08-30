#include "pch.h"
#include "UIPosition.h"

float2 UIPosition::calculateCenter()
{
	return float2(m_left + (m_width * 0.5f), m_top + (m_height * 0.5f));
}

void UIPosition::calculateUIPosition()
{
	float2 topLeftCorner = m_position - float2(m_width, m_height) * float2((float)m_horiAlign, (float)m_verAlign) * 0.5f;
	float2 bottomRightCorner = topLeftCorner + float2(m_width, m_height);
	m_left = topLeftCorner.x;
	m_right = bottomRightCorner.x;
	m_top = topLeftCorner.y;
	m_bottom = bottomRightCorner.y;
	m_width = calculateWidth();
	m_height = calculateHeight();
	m_center = calculateCenter();
	m_position = getPosition(m_horiAlign, m_verAlign);
}

float UIPosition::calculateWidth()
{
	float width = m_right - m_left;
	if (width < 0.0f)
	{
		width = width * (-1.0f);
	}
	return width;
}

float UIPosition::calculateHeight()
{
	float height = m_bottom - m_top;
	if (height < 0.0f)
	{
		height = height * (-1.0f);
	}
	return height;
}

//Default constructor
UIPosition::UIPosition(float2 position, float2 size, HorAlign horAlign, VerAlign verAlign)
{
	// Fetch position data
	float2 topLeftCorner = position - size * float2((float)horAlign, (float)verAlign) * 0.5f;
	float2 bottomRightCorner = topLeftCorner + size;
	m_left = topLeftCorner.x;
	m_right = bottomRightCorner.x;
	m_top = topLeftCorner.y;
	m_bottom = bottomRightCorner.y;
	m_width = calculateWidth();
	m_height = calculateHeight();
	m_center = calculateCenter();
	m_horiAlign = horAlign;
	m_verAlign = verAlign;
	m_position = position;
}

UIPosition::UIPosition(float left, float top, float right, float bottom)
{
	m_left = left;
	m_right = right;
	m_top = top;
	m_bottom = bottom;
	m_width = calculateWidth();
	m_height = calculateHeight();
	m_center = calculateCenter();
	m_horiAlign = HorAlign::Left;
	m_verAlign = VerAlign::Top;
	m_position = getPosition(m_horiAlign, m_verAlign);
}

UIPosition::UIPosition(const D2D1_RECT_F& rect)
{
	// Fetch position data
	m_left = rect.left;
	m_right = rect.right;
	m_top = rect.top;
	m_bottom = rect.bottom;
	m_width = calculateWidth();
	m_height = calculateHeight();
	m_center = calculateCenter();
	m_horiAlign = HorAlign::Center;
	m_verAlign = VerAlign::Center;
	m_position = m_center;
}

UIRect UIPosition::getRect() const
{
	return UIRect(
		m_left,
		m_top,
		m_right,
		m_bottom
	);
}

float2 UIPosition::getPosition() const
{
	return m_position;
}


float2 UIPosition::getPosition(HorAlign horAlign, VerAlign verAlign) const
{
	float2 position = float2(0.0f);

	//Horizontal
	if (horAlign == HorAlign::Center) {
		position.x = m_center.x;
	}
	else if (horAlign == HorAlign::Left) {
		position.x = m_left;
	}
	else if (horAlign == HorAlign::Right) {
		position.x = m_right;
	}

	//Vertical
	if (verAlign == VerAlign::Center) {
		position.y = m_center.x;
	}
	else if (verAlign == VerAlign::Top) {
		position.y = m_top;
	}
	else if (verAlign == VerAlign::Bottom) {
		position.y = m_bottom;
	}


	return position;
}

HorAlign UIPosition::getHorizontalAlignment() const
{
	return m_horiAlign;
}

VerAlign UIPosition::getVerticalAlignment() const
{
	return m_verAlign;
}

float2 UIPosition::getSize() const
{
	return float2(m_width, m_height);
}

float2 UIPosition::getCenter() const
{
	return m_center;
}

float UIPosition::getWidth() const
{
	return m_width;
}

float UIPosition::getHeight() const
{
	return m_height;
}

float UIPosition::getLeftEdge() const
{
	return m_left;
}

float UIPosition::getRightEdge() const
{
	return m_right;
}

float UIPosition::getTopEdge() const
{
	return m_top;
}

float UIPosition::getBottomEdge() const
{
	return m_bottom;
}

void UIPosition::setPosition(float2 position) {
	m_position = position;
	calculateUIPosition();
}

void UIPosition::setSize(float2 size) {
	m_width = size.x;
	m_height = size.y;
	calculateUIPosition();
}


void UIPosition::setAlignment(HorAlign horAlign, VerAlign verAlign) {
	m_horiAlign = horAlign;
	m_verAlign = verAlign;
	calculateUIPosition();
}



