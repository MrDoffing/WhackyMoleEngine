#pragma once
#include "UIComponent.h"
#include "SVGLoader.h"
#include "NetworkUtility.h"
#include "DynamicBrush.h"
#include "Text.h"

class PowerupSlots : public UIComponent
{
private:
	float m_radius = 50.f;
	std::array<SVGLoader, (int)PowerupType::LENGTH> m_powerupSymbols;
	std::vector<PowerupType> m_powerups;
	Text m_text;

	DynamicBrush m_radialBrush;

private:
	void draw(const D2D1::Matrix3x2F& transform) override;

	void drawSlot(const D2D1::Matrix3x2F& transform, float radius, PowerupType type);

public:
	PowerupSlots();

	void pushPowerup(PowerupType type);
	void popPowerup();

};