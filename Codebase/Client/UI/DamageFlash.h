#pragma once
#include "Widgets/UIComponent.h"

class DamageFlash : public UIComponent
{
private:
	Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> m_gradientBrush;
	Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> m_gradientStops;
	D2D1_RECT_F m_position;
	float m_opacity;

	bool setGradientProperties();
	void createGradientBrush();
	void scale() override;
	void update() override;
public:
	DamageFlash() noexcept;
	virtual ~DamageFlash() = default;

	void setOpactiy(float alpha);
	void render() override;
};