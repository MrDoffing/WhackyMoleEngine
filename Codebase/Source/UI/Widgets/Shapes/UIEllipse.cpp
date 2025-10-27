#include "pch.h"
#include "UIEllipse.h"

void UIEllipse::refreshUI()
{

}

void UIEllipse::draw(const D2D1::Matrix3x2F& transform)
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	float2 pos((rect.right + rect.left) / 2, (rect.bottom + rect.top) / 2);
	float2 radiusXY((rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2);
	// Fill Rectangle
	if (!m_brush_fill.isNull()) {
		Graphics2D::FillEllipse(D2D1::Ellipse(D2D1::Point2F(pos.x, pos.y), radiusXY.x, radiusXY.y), m_brush_fill.getBrush());
	}

	// Outline
	if (m_outlineThickness > 0.f && !m_brush_outline.isNull()) {
		Graphics2D::DrawEllipse(D2D1::Ellipse(D2D1::Point2F(pos.x, pos.y), radiusXY.x, radiusXY.y), m_brush_outline.getBrush(), m_outlineThickness);
	}
}

bool UIEllipse::checkMouseIntersection()
{
	if (!isVisible())
		return false;
	D2D1_RECT_F rect = m_UIPosition.getRect();
	float2 relativeMP = UIComponent::getRelativeMousePosition();
	float2 radius((rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2);
	float2 pos((rect.right + rect.left) / 2, (rect.bottom + rect.top) / 2);
	bool intersects = pow((relativeMP.x - pos.x) / radius.x, 2) + pow((relativeMP.y - pos.y) / radius.y, 2) < 1.f;
	return intersects;
}

DynamicBrush& UIEllipse::getFillBrush()
{
	return m_brush_fill;
}

DynamicBrush& UIEllipse::getOutlineBrush()
{
	return m_brush_outline;
}

void UIEllipse::setVerticalFillGradient(Color colorTopEdge, Color colorBottomEdge)
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	m_brush_fill.createLinearGradient(float2(rect.left, rect.top), float2(rect.left, rect.bottom), colorTopEdge, colorBottomEdge);
}

void UIEllipse::setHorizontalFillGradient(Color colorLeftEdge, Color colorRightEdge)
{
	D2D1_RECT_F rect = m_UIPosition.getRect();
	m_brush_fill.createLinearGradient(float2(rect.left, rect.top), float2(rect.right, rect.top), colorLeftEdge, colorRightEdge);
}

void UIEllipse::setCenterFillGradient(Color colorCenter, Color colorEdge)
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

void UIEllipse::setOutlineThickness(float thickness)
{
	m_outlineThickness = thickness;
}

void UIEllipse::setSolidOutline(Color color, float thickness)
{
	setOutlineThickness(thickness);
	getOutlineBrush().setSolidColor(color);
}

void UIEllipse::setSolidFillColor(Color color)
{
	m_brush_fill.setSolidColor(color);
}

UIEllipse::UIEllipse(UIPosition position)
{
	setUIPosition(position);

	m_brush_fill.setSolidColor(Color(0xffffff, 1.f)); // default color
}
