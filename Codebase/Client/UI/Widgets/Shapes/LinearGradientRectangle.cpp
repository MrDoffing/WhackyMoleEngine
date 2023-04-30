#include "pch.h"
#include "LinearGradientRectangle.h"

void LinearGradientRectangle::draw(const D2D1::Matrix3x2F& transform)
{
	D2D1_RECT_F rect = getLocalRect();
	// Fill Rectangle
	ID2D1Brush* brush;
	if (m_gradientBrush.Get())
		brush = m_gradientBrush.Get();
	else {
		setBrush(m_color);
		brush = m_brush.Get();
	}
	
	if (m_rounded > 0.f)
		Graphics2D::FillRoundedRectangle(D2D1::RoundedRect(rect, m_rounded, m_rounded), brush);
	else
		Graphics2D::FillRectangle(rect, brush);

	// Outline
	if (m_outlineThickness > 0.f) {
		ID2D1Brush* outlineBrush;
		if (m_gradientOutlineBrush.Get())
			outlineBrush = m_gradientOutlineBrush.Get();
		else {
			setBrush(m_outlineColor);
			outlineBrush = m_brush.Get();
		}
		if (m_rounded > 0.f)
			Graphics2D::DrawRoundedRectangle(D2D1::RoundedRect(rect, m_rounded, m_rounded), outlineBrush, m_outlineThickness);
		else
			Graphics2D::DrawRectangle(rect, outlineBrush, m_outlineThickness);
	}
}

void LinearGradientRectangle::onRectChange(const D2D1_RECT_F& rect)
{

}

HRESULT LinearGradientRectangle::createLinearGradient(float2 pointBegin, Color colorBegin, float2 pointEnd, Color colorEnd, ID2D1LinearGradientBrush** gradientBrush)
{
	Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> pGradientStops;
	D2D1_GRADIENT_STOP gradientStops[2];
	gradientStops[0].color = D2D1::ColorF(colorBegin.m_color, colorBegin.m_opacity);
	gradientStops[0].position = 0.0f;
	gradientStops[1].color = D2D1::ColorF(colorEnd.m_color, colorEnd.m_opacity);
	gradientStops[1].position = 1.0f;
	HRESULT hr = Graphics2D::CreateGradientStopCollection(gradientStops, ARRAYSIZE(gradientStops), D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, pGradientStops.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		return hr;
	D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES p;
	p.startPoint = D2D1::Point2F(pointBegin.x, pointBegin.y);
	p.endPoint = D2D1::Point2F(pointEnd.x, pointEnd.y);
	hr = Graphics2D::CreateLinearGradientBrush(p, pGradientStops.Get(), gradientBrush);
	return hr;
}

void LinearGradientRectangle::setColor(Color color)
{
	m_color = color;
	m_gradientBrush.Reset(); // solid color overwrites gradient
}

void LinearGradientRectangle::setOutlineColor(Color color)
{
	m_outlineColor = color;
	m_gradientOutlineBrush.Reset(); // solid color overwrites gradient
}

void LinearGradientRectangle::setGradient(float2 pointBegin, Color colorBegin, float2 pointEnd, Color colorEnd)
{
	createLinearGradient(pointBegin, colorBegin, pointEnd, colorEnd, m_gradientBrush.ReleaseAndGetAddressOf());
}

void LinearGradientRectangle::setOutlineGradient(float2 pointBegin, Color colorBegin, float2 pointEnd, Color colorEnd)
{
	createLinearGradient(pointBegin, colorBegin, pointEnd, colorEnd, m_gradientOutlineBrush.ReleaseAndGetAddressOf());
}

void LinearGradientRectangle::setNormalizedGradient(float2 pointBeginNorm, Color colorBegin, float2 pointEndNorm, Color colorEnd)
{
	D2D1_RECT_F rect = getLocalRect();
	setGradient(
		float2(
			Lerp(rect.left, rect.right, pointBeginNorm.x),
			Lerp(rect.top, rect.bottom, pointBeginNorm.y)),
		colorBegin,
		float2(
			Lerp(rect.left, rect.right, pointEndNorm.x),
			Lerp(rect.top, rect.bottom, pointEndNorm.y)),
		colorEnd);
}

void LinearGradientRectangle::setNormalizedOutlineGradient(float2 pointBeginNorm, Color colorBegin, float2 pointEndNorm, Color colorEnd)
{
	D2D1_RECT_F rect = getLocalRect();
	setOutlineGradient(
		float2(
			Lerp(rect.left, rect.right, pointBeginNorm.x),
			Lerp(rect.top, rect.bottom, pointBeginNorm.y)),
		colorBegin,
		float2(
			Lerp(rect.left, rect.right, pointEndNorm.x),
			Lerp(rect.top, rect.bottom, pointEndNorm.y)),
		colorEnd);
}

void LinearGradientRectangle::setRoundness(float rounding)
{
	m_rounded = rounding;
}

void LinearGradientRectangle::setOutlineThickness(float thickness)
{
	m_outlineThickness = thickness;
}

void LinearGradientRectangle::setOutline(Color color, float thickness)
{
	setOutlineColor(color);
	setOutlineThickness(thickness);
}

LinearGradientRectangle::LinearGradientRectangle(GridPosition position)
{
	setGridPosition(position);
}
