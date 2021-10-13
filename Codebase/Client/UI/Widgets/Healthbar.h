#pragma once
#include "UIComponent.h"

class Healthbar : public UIComponent
{
private:
	D2D1_ROUNDED_RECT m_health;
	D2D1_ROUNDED_RECT m_bar;

	float m_currentPercentage;
	float m_maxHealth;
	float m_currentHealth;
	float m_barWidth;

	Color m_healthColor;
	Color m_barColor;
	Color m_emptyBarColor;
public:
	Healthbar(GridPosition position, float currentHealthPercentage, float maxHealth) noexcept;
	virtual ~Healthbar() = default;

	void scale() override;
	void update() override;
	void render() override;
};

