#pragma once
#include "UIComponent.h"
#include "DynamicBrush.h"

class UIRectangle : public UIComponent
{
private:
	DynamicBrush m_brush_fill;
	DynamicBrush m_brush_outline;

	float m_rounded = 0.f;

	float m_outlineThickness = 0.f;

private:
	void draw(const D2D1::Matrix3x2F& transform) override;
	void onRectChange(const D2D1_RECT_F& rect) override;

public:
	DynamicBrush& getFillBrush();
	DynamicBrush& getOutlineBrush();

	void setVerticalFillGradient(Color colorTopEdge, Color colorBottomEdge);
	void setHorizontalFillGradient(Color colorLeftEdge, Color colorRightEdge);
	void setCenterFillGradient(Color colorCenter, Color colorEdge);

	void setRoundness(float rounding = 5.f);
	void setOutlineThickness(float thickness = 2.5f);
	void setSolidOutline(Color color, float thickness);
	void setSolidFillColor(Color color);

	UIRectangle(GridPosition position = GridPosition());
};