#pragma once
#include "UIComponent.h"

class ScreenFlash : public UIComponent
{
public:
	enum FlashType
	{
		Healing,
		Hurt,
		Damage,
	};
private:
	std::shared_ptr<UIRectangle> m_screen;
	Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> m_gradientStops;
	float animationTimer = 0.0f;
	float m_flashOpacity = GamePalette::ScreenFlash::Damage::Middle.m_opacity;
	float m_opacity = 1.0f;

	FlashType m_type;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:

	ScreenFlash(FlashType type = FlashType::Damage) noexcept;
	virtual ~ScreenFlash() = default;


	void setOpactiy(float alpha);
	void updateFlashAnimation(double dt);
};