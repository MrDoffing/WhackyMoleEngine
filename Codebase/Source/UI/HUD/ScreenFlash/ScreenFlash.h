#pragma once
#include "UIComponent.h"

class DamageFlash : public UIComponent
{
private:
	Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> m_gradientBrush;
	Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> m_gradientStops;
	D2D1_RECT_F m_position;
	float m_opacity = 0.f;

	bool m_healing = false;	//Render green flash instead of red

	bool setGradientProperties();
	void createGradientBrush();
	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	enum FlashType
	{
		Healing,
		Damage,
	};

	DamageFlash(FlashType type = FlashType::Damage) noexcept;
	virtual ~DamageFlash() = default;

	void setOpactiy(float alpha);
	void setHealing(bool heal);
};