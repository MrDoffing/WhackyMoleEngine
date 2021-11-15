#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/SVGLoader.h"

class Cooldown : public UIComponent {
private:
	std::vector<D2D1_RECT_F> m_charges;
	D2D1_RECT_F m_position;
	D2D1_RECT_F m_cooldown;
	SVGLoader m_icon;

	int m_chargesLeft;
	float m_chargeDistance;

	Color m_backgroundColor;
	Color m_cooldownColor;
	Color m_chargeColor;
	void scale() override;
	void update() override;
	void draw() override;
public:
	Cooldown(GridPosition position = GridPosition(), std::wstring svgFile = L"bombCooldown.svg") noexcept;
	virtual ~Cooldown() = default;

	void setChargeAmount(int amount);

	void updateChargeFeedback(int amount);
	void updateCooldown(float percentage);
};