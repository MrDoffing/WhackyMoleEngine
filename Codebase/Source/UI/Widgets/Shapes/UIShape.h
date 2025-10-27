#pragma once

#include "UIComponent.h"
#include "DynamicBrush.h"

class Arc
{
public:
	float2 m_point;
	float2 m_size;
	float m_rotationAngle;
};

class UIShape : public UIComponent
{
private:
	DynamicBrush m_brush_fill;
	DynamicBrush m_brush_outline;

	float m_outlineThickness = 0.f;

	Microsoft::WRL::ComPtr<ID2D1PathGeometry> m_pathGeometry;

private:
	void draw(const D2D1::Matrix3x2F& transform) override;
	void refreshUI() override;
public:
	enum class ShapeType {
		Line,
		Arc,
		Bezier
	};
	bool checkMouseIntersection() override;

	DynamicBrush& getFillBrush();
	DynamicBrush& getOutlineBrush();

	void setOutlineThickness(float thickness = 2.5f);
	void setSolidOutline(Color color, float thickness);
	void setSolidFillColor(Color color);

	void createShape(const std::vector<float2>& points);

	UIShape();
};