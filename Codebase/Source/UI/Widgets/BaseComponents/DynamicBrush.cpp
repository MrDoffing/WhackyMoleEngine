#include "pch.h"
#include "DynamicBrush.h"
#include "ErrorLogger.h"
#include "Graphics2D.h"

ID2D1Brush* DynamicBrush::getBrush()
{
	switch (m_brushType)
	{
	case DynamicBrush::BrushType::None:
		return nullptr;
		break;
	case DynamicBrush::BrushType::Solid:
		return m_brush_solid.Get();
		break;
	case DynamicBrush::BrushType::LinearGradient:
		return m_brush_linearGradient.Get();
		break;
	case DynamicBrush::BrushType::RadialGradient:
		return m_brush_radialGradient.Get();
		break;
	default:
		return nullptr;
		break;
	}
}

DynamicBrush::BrushType DynamicBrush::getBrushType() const
{
	return m_brushType;
}

bool DynamicBrush::isNull() const
{
	return (m_brushType == BrushType::None);
}

void DynamicBrush::setOpacity(float opacity)
{
	ID2D1Brush* brush = getBrush();
	if (brush == nullptr)
		return;

	brush->SetOpacity(opacity);
}

void DynamicBrush::setTransform(const D2D1_MATRIX_3X2_F& matrix)
{
	ID2D1Brush* brush = getBrush();
	if (brush == nullptr)
		return;

	brush->SetTransform(matrix);
}

void DynamicBrush::createSolidBrush(Color color)
{
	reset();
	m_brushType = BrushType::Solid;

	HRESULT hr = Graphics2D::CreateSolidColorBrush(D2D1::ColorF(color.m_color, color.m_opacity), m_brush_solid.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(DynamicBrush::createSolidBrush) Failed to create solid brush!\n", hr);
}

void DynamicBrush::createLinearGradient(float2 pointBegin, float2 pointEnd, Color colorBegin, Color colorEnd)
{
	std::vector<D2D1_GRADIENT_STOP> gradientStops;
	gradientStops.resize(2);
	gradientStops[0] = { 0.f, D2D1::ColorF(colorBegin.m_color, colorBegin.m_opacity) };
	gradientStops[1] = { 1.f, D2D1::ColorF(colorEnd.m_color, colorEnd.m_opacity) };
	createLinearGradient(pointBegin, pointEnd, gradientStops);
}

void DynamicBrush::createLinearGradient(float2 pointBegin, float2 pointEnd, std::vector<D2D1_GRADIENT_STOP> colorStops)
{
	reset();
	m_brushType = BrushType::LinearGradient;

	Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> gradientStopCollection;
	HRESULT hr = Graphics2D::CreateGradientStopCollection(colorStops.data(), (UINT32)colorStops.size(), D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, gradientStopCollection.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(DynamicBrush::createLinearGradient) Failed to create gradient stop collection!\n", hr);
	D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES p;
	p.startPoint = D2D1::Point2F(pointBegin.x, pointBegin.y);
	p.endPoint = D2D1::Point2F(pointEnd.x, pointEnd.y);
	hr = Graphics2D::CreateLinearGradientBrush(p, gradientStopCollection.Get(), m_brush_linearGradient.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(DynamicBrush::createLinearGradient) Failed to create linear gradient brush!\n", hr);
}

void DynamicBrush::createRadialGradient(float2 center, float2 radiusXY, float2 originOffset, Color colorCenter, Color colorEdge)
{
	std::vector<D2D1_GRADIENT_STOP> gradientStops;
	gradientStops.resize(2);
	gradientStops[0] = { 0.f, D2D1::ColorF(colorCenter.m_color, colorCenter.m_opacity) };
	gradientStops[1] = { 1.f, D2D1::ColorF(colorEdge.m_color, colorEdge.m_opacity) };
	createRadialGradient(center, radiusXY, originOffset, gradientStops);
}

void DynamicBrush::createRadialGradient(float2 center, float2 radiusXY, float2 originOffset, std::vector<D2D1_GRADIENT_STOP> colorStops)
{
	reset();
	m_brushType = BrushType::RadialGradient;

	Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> gradientStopCollection;
	HRESULT hr = Graphics2D::CreateGradientStopCollection(colorStops.data(), (UINT32)colorStops.size(), D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, gradientStopCollection.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(DynamicBrush::createRadialGradient) Failed to create gradient stop collection!\n", hr);
	D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES p;
	p.center = D2D1::Point2F(center.x, center.y);
	p.radiusX = radiusXY.x;
	p.radiusY = radiusXY.y;
	p.gradientOriginOffset = D2D1::Point2F(originOffset.x, originOffset.y);
	hr = Graphics2D::CreateRadialGradientBrush(p, gradientStopCollection.Get(), m_brush_radialGradient.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(DynamicBrush::createRadialGradient) Failed to create radial gradient brush!\n", hr);
}

void DynamicBrush::setSolidColor(Color color)
{
	if (m_brushType == BrushType::None)
		createSolidBrush(color);
	else if (m_brushType == BrushType::Solid)
		m_brush_solid->SetColor(D2D1::ColorF(color.m_color, color.m_opacity));
}

void DynamicBrush::setLinearGradientPoints(float2 pointBegin, float2 pointEnd)
{
	if (m_brush_linearGradient.Get() == nullptr)
		return;

	m_brush_linearGradient->SetStartPoint(D2D1::Point2F(pointBegin.x, pointBegin.y));
	m_brush_linearGradient->SetEndPoint(D2D1::Point2F(pointEnd.x, pointEnd.y));
}

void DynamicBrush::setRadialGradientCenter(float2 center)
{
	if (m_brush_radialGradient.Get() == nullptr)
		return;

	m_brush_radialGradient->SetCenter(D2D1::Point2F(center.x, center.y));
}

void DynamicBrush::setRadialGradientRadius(float2 radiusXY)
{
	if (m_brush_radialGradient.Get() == nullptr)
		return;

	m_brush_radialGradient->SetRadiusX(radiusXY.x);
	m_brush_radialGradient->SetRadiusY(radiusXY.y);
}

void DynamicBrush::setRadialGradientOriginOffset(float2 originOffset)
{
	if (m_brush_radialGradient.Get() == nullptr)
		return;

	m_brush_radialGradient->SetGradientOriginOffset(D2D1::Point2F(originOffset.x, originOffset.y));
}

void DynamicBrush::reset()
{
	m_brush_solid.Reset();
	m_brush_linearGradient.Reset();
	m_brush_radialGradient.Reset();
	m_brushType = BrushType::None;
}

DynamicBrush::DynamicBrush()
{
}
