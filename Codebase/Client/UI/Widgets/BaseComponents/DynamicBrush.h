#pragma once
#include "Color.h"

class DynamicBrush
{
public:
	enum class BrushType {
		None,
		Solid,
		LinearGradient,
		RadialGradient
	};
private:
	BrushType m_brushType = BrushType::None;
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_brush_solid;
	Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> m_brush_linearGradient;
	Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> m_brush_radialGradient;

public:
	// Returns the initialized brush.
	// Returns nullptr if no brush is initialized.
	ID2D1Brush* getBrush();
	BrushType getBrushType() const;
	bool isNull() const;

	void setOpacity(float opacity);
	void setTransform(const D2D1_MATRIX_3X2_F& matrix);

	void createSolidBrush(Color color);
	void createLinearGradient(float2 pointBegin, float2 pointEnd, Color colorBegin, Color colorEnd);
	void createLinearGradient(float2 pointBegin, float2 pointEnd, std::vector<D2D1_GRADIENT_STOP> colorStops);
	void createRadialGradient(float2 center, float2 radiusXY, float2 originOffset, Color colorCenter, Color colorEdge);
	void createRadialGradient(float2 center, float2 radiusXY, float2 originOffset, std::vector<D2D1_GRADIENT_STOP> colorStops);

	// Sets solid color.
	// Create solid brush if brush is null
	void setSolidColor(Color color);
	void setLinearGradientPoints(float2 pointBegin, float2 pointEnd);
	void setRadialGradientCenter(float2 center);
	void setRadialGradientRadius(float2 radiusXY);
	void setRadialGradientOriginOffset(float2 originOffset);

	void reset();

	DynamicBrush();
};