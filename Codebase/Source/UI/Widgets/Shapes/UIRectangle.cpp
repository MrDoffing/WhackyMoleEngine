#include "pch.h"
#include "UIRectangle.h"

void UIRectangle::refreshUI()
{
}

void UIRectangle::draw(const D2D1::Matrix3x2F& transform)
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	// Fill Rectangle
	if (!m_brush_fill.isNull()) {
		if (m_rounded > 0.f)
			Graphics2D::FillRoundedRectangle(D2D1::RoundedRect(rect, m_rounded, m_rounded), m_brush_fill.getBrush());
		else
			Graphics2D::FillRectangle(rect, m_brush_fill.getBrush());
	}

	// Outline
	if (m_outlineThickness > 0.f && !m_brush_outline.isNull()) {
		if (m_rounded > 0.f)
			Graphics2D::DrawRoundedRectangle(D2D1::RoundedRect(rect, m_rounded, m_rounded), m_brush_outline.getBrush(), m_outlineThickness);
		else
			Graphics2D::DrawRectangle(rect, m_brush_outline.getBrush(), m_outlineThickness);
	}
}

DynamicBrush& UIRectangle::getFillBrush()
{
	return m_brush_fill;
}

DynamicBrush& UIRectangle::getOutlineBrush()
{
	return m_brush_outline;
}

void UIRectangle::setVerticalFillGradient(Color colorTopEdge, Color colorBottomEdge)
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	m_brush_fill.createLinearGradient(float2(rect.left, rect.top), float2(rect.left, rect.bottom), colorTopEdge, colorBottomEdge);
}

void UIRectangle::setHorizontalFillGradient(Color colorLeftEdge, Color colorRightEdge)
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	m_brush_fill.createLinearGradient(float2(rect.left, rect.top), float2(rect.right, rect.top), colorLeftEdge, colorRightEdge);
}

void UIRectangle::setCenterFillGradient(Color colorCenter, Color colorEdge)
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	float2 p1(rect.left, rect.top);
	float2 p2(rect.right, rect.bottom);
	m_brush_fill.createRadialGradient(
		(p1 + p2) / 2, // center (middle of rect)
		(p2 - p1) / 2, // radius (half of rect size)
		float2(0, 0),
		colorCenter,
		colorEdge);
}

void UIRectangle::setRoundness(float rounding)
{
	m_rounded = rounding;
}

void UIRectangle::setOutlineThickness(float thickness)
{
	m_outlineThickness = thickness;
}

void UIRectangle::setSolidOutline(Color color, float thickness)
{
	setOutlineThickness(thickness);
	getOutlineBrush().setSolidColor(color);
}

void UIRectangle::setSolidFillColor(Color color)
{
	m_brush_fill.setSolidColor(color);
}

UIRectangle::UIRectangle(UIPosition position)
{
	setUIPosition(position);

	m_brush_fill.setSolidColor(Color(0xffffff, 1.f)); // default color
}
