#include "pch.h"
#include "_UIWidgets.h"
#include "ScreenFlash.h"

void ScreenFlash::scale()
{
	// This widget should not be scaled
}

void ScreenFlash::update()
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	float2 pos = screenSize * 0.5f;
	float2 size = screenSize * 1.0f;

	if (m_type == ScreenFlash::Hurt) {
		m_screen->getFillBrush().createRadialGradient(
			pos,
			size,
			float2(0.0f, 0.0f),
			{
				D2D1::GradientStop(0.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.4f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.7f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Middle.m_color, m_flashOpacity * m_opacity)),
				D2D1::GradientStop(1.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Outer.m_color, GamePalette::ScreenFlash::Damage::Outer.m_opacity * m_opacity))
			}
		);
	}
	else if (m_type == ScreenFlash::Healing) {
		m_screen->getFillBrush().createRadialGradient(
			pos,
			size,
			float2(0.0f, 0.0f),
			{
				D2D1::GradientStop(0.0f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Inner.m_color, GamePalette::ScreenFlash::Healing::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.4f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Inner.m_color, GamePalette::ScreenFlash::Healing::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.7f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Middle.m_color, m_flashOpacity * m_opacity)),
				D2D1::GradientStop(1.0f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Outer.m_color, GamePalette::ScreenFlash::Healing::Outer.m_opacity * m_opacity))
			}
		);
	}
	else {
		//Temp
		m_screen->getFillBrush().createRadialGradient(
			pos,
			size,
			float2(0.0f, 0.0f),
			{
				D2D1::GradientStop(0.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.4f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.7f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Middle.m_color, GamePalette::ScreenFlash::Damage::Middle.m_opacity * m_opacity)),
				D2D1::GradientStop(1.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Outer.m_color, GamePalette::ScreenFlash::Damage::Outer.m_opacity * m_opacity))
			}
		);
	}
}

void ScreenFlash::draw(const D2D1::Matrix3x2F& transform)
{
	m_screen->render();
}

ScreenFlash::ScreenFlash(FlashType type) noexcept
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	float2 pos = screenSize * 0.5f;
	float2 size = screenSize * 1.0f;
	m_type = type;

	m_screen = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
	if (m_type == ScreenFlash::Hurt) {
		m_screen->getFillBrush().createRadialGradient(
			pos,
			size,
			float2(0.0f, 0.0f),
			{
				D2D1::GradientStop(0.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.4f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.7f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Middle.m_color, GamePalette::ScreenFlash::Damage::Middle.m_opacity * m_opacity)),
				D2D1::GradientStop(1.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Outer.m_color, GamePalette::ScreenFlash::Damage::Outer.m_opacity * m_opacity))
			}
		);
	}
	else if (m_type == ScreenFlash::Healing) {
		m_screen->getFillBrush().createRadialGradient(
			pos,
			size,
			float2(0.0f, 0.0f),
			{
				D2D1::GradientStop(0.0f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Inner.m_color, GamePalette::ScreenFlash::Healing::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.4f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Inner.m_color, GamePalette::ScreenFlash::Healing::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.7f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Middle.m_color, GamePalette::ScreenFlash::Healing::Middle.m_opacity * m_opacity)),
				D2D1::GradientStop(1.0f, D2D1::ColorF(GamePalette::ScreenFlash::Healing::Outer.m_color, GamePalette::ScreenFlash::Healing::Outer.m_opacity * m_opacity))
			}
		);
	}
	else {
		//Temp
		m_screen->getFillBrush().createRadialGradient(
			pos,
			size,
			float2(0.0f, 0.0f),
			{
				D2D1::GradientStop(0.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.4f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Inner.m_color, GamePalette::ScreenFlash::Damage::Inner.m_opacity * m_opacity)),
				D2D1::GradientStop(0.7f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Middle.m_color, GamePalette::ScreenFlash::Damage::Middle.m_opacity * m_opacity)),
				D2D1::GradientStop(1.0f, D2D1::ColorF(GamePalette::ScreenFlash::Damage::Outer.m_color, GamePalette::ScreenFlash::Damage::Outer.m_opacity * m_opacity))
			}
		);
	}
}

void ScreenFlash::setOpactiy(float alpha)
{
	if (alpha <= 0.0f)
		this->setVisibility(false);
	else
		this->setVisibility(true);

	this->m_opacity = alpha;
}

void ScreenFlash::updateFlashAnimation(double dt)
{
	// Update animation of the objects
	animationTimer += (float)dt;
	float animationLoop = 2.0f;
	float animationSpeed = 1.0f;
	float baseOpacity = 0.25f;
	float intensity = 0.25;

	if (m_type == ScreenFlash::Hurt) {
		animationLoop = 1.0f;
		baseOpacity = 0.4f;

		// Pulse animation
		float animation = Map(fmod(animationTimer, animationLoop), 0, animationLoop, 0, 1);
		float PulseAnimation = animation * DirectX::XM_PI * 1.0f * animationSpeed;
		m_flashOpacity = baseOpacity + sin(PulseAnimation) * intensity;
	}
	else if (m_type == ScreenFlash::Healing) {
		// Pulse animation
		float animation = Map(fmod(animationTimer, animationLoop), 0, animationLoop, 0, 1);
		float PulseAnimation = animation * DirectX::XM_PI * 1.0f * animationSpeed;
		m_flashOpacity = baseOpacity + sin(PulseAnimation) * intensity;

		//TODO: Add "+" animations here later
	}
	else if (m_type == ScreenFlash::Damage) {
		//TODO: directional flashes at some point
	}



	if (isVisible()) {
		update();
	}
}
