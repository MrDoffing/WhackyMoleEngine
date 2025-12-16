#include "pch.h"
#include "UIShape.h"

void UIShape::draw(const D2D1::Matrix3x2F& transform)
{
	if (m_pathGeometry == nullptr)
		return;

	// Outline
	if (m_outlineThickness > 0.f && !m_brush_outline.isNull())
	{
		Graphics2D::DrawGeometry(m_pathGeometry.Get(), m_brush_outline.getBrush(), m_outlineThickness);
	}

	// Fill shape
	if (!m_brush_fill.isNull())
	{
		Graphics2D::FillGeometry(m_pathGeometry.Get(), m_brush_fill.getBrush());
	}
}

void UIShape::refreshUI()
{
}

bool UIShape::checkMouseIntersection()
{
	if (!isVisible())
		return false;
	if (IO::get()->getMouseMode() != DirectX::Mouse::Mode::MODE_ABSOLUTE)
		return false; // wrong mouse mode
	if (m_pathGeometry == nullptr)
		return false;
	float2 relativeMP = UIComponent::getRelativeMousePosition();

	BOOL intersect = false;
	D2D1_MATRIX_3X2_F matrix = D2D1::Matrix3x2F::Identity();
	m_pathGeometry->FillContainsPoint(D2D1::Point2F(relativeMP.x, relativeMP.y), matrix, &intersect);
	return intersect;
}

DynamicBrush& UIShape::getFillBrush()
{
	return m_brush_fill;
}

DynamicBrush& UIShape::getOutlineBrush()
{
	return m_brush_outline;
}

void UIShape::setOutlineThickness(float thickness)
{
	m_outlineThickness = thickness;
}

void UIShape::setSolidOutline(Color color, float thickness)
{
	setOutlineThickness(thickness);
	getOutlineBrush().setSolidColor(color);
}

void UIShape::setSolidFillColor(Color color)
{
	m_brush_fill.setSolidColor(color);
}

void UIShape::createShape(const std::vector<float2>& points)
{
	Graphics::lockDC(); // lock use of ID2D1Factory
	// Create a path geometry
	ID2D1Factory* factory = Graphics::get2Dfactory();
	Microsoft::WRL::ComPtr<ID2D1PathGeometry> pathGeometry;
	Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;

	if (factory->CreatePathGeometry(pathGeometry.GetAddressOf()) != S_OK) {
		Graphics::unlockDC();
		return; // Failed to create path geometry
	}

	if (pathGeometry->Open(sink.GetAddressOf()) != S_OK) {
		Graphics::unlockDC();
		return; // Failed to open geometry sink
	}

	Graphics::unlockDC();

	sink->SetFillMode(D2D1_FILL_MODE_WINDING);

	sink->BeginFigure(
		D2D1::Point2F(points[0].x, points[0].y),
		D2D1_FIGURE_BEGIN_FILLED
	);

	for (size_t i = 1; i < points.size(); i++)
	{
		sink->AddLine(D2D1::Point2F(points[i].x, points[i].y));
	}

	sink->EndFigure(D2D1_FIGURE_END_CLOSED);

	if (sink->Close() != S_OK)
		return; // Failed to close geometry sink

	m_pathGeometry = pathGeometry;
}

UIShape::UIShape()
{
	m_brush_fill.setSolidColor(Color(0xffffff, 1.f)); // default color
}
