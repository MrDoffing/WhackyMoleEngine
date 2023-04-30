#pragma once
#include "UIComponent.h"

class LinearGradientRectangle : public UIComponent
{
private:
	Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> m_gradientBrush;
	Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> m_gradientOutlineBrush;
	Color m_color;
	Color m_outlineColor;

	float m_rounded = 0.f;

	float m_outlineThickness = 0.f;

private:
	void draw(const D2D1::Matrix3x2F& transform) override;
	void onRectChange(const D2D1_RECT_F& rect) override;

	static HRESULT createLinearGradient(float2 pointBegin, Color colorBegin, float2 pointEnd, Color colorEnd, ID2D1LinearGradientBrush** gradientBrush);

public:
	void setColor(Color color);
	void setOutlineColor(Color color);
	void setGradient(float2 pointBegin, Color colorBegin, float2 pointEnd, Color colorEnd);
	void setOutlineGradient(float2 pointBegin, Color colorBegin, float2 pointEnd, Color colorEnd);
	void setNormalizedGradient(float2 pointBeginNorm, Color colorBegin, float2 pointEndNorm, Color colorEnd);
	void setNormalizedOutlineGradient(float2 pointBeginNorm, Color colorBegin, float2 pointEndNorm, Color colorEnd);
	void setRoundness(float rounding = 5.f);
	void setOutlineThickness(float thickness = 2.5f);
	void setOutline(Color color, float thickness);

	LinearGradientRectangle(GridPosition position = GridPosition());
};