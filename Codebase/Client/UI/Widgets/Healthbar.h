#pragma once
#include "UIComponent.h"
#include "Image.h"

class Healthbar : public UIComponent
{
private:
	D2D1_ROUNDED_RECT m_health;
	D2D1_ROUNDED_RECT m_bar;

	float m_imageSize;
	Image m_heart;
	Image m_brokenHeart;

	float m_currentPercentage;
	float m_maxHealth;
	float m_currentHealth;
	float m_barWidth;

	Color m_healthColor;
	Color m_barColor;
	Color m_emptyBarColor;

	void updateHealth();
public:
	Healthbar(GridPosition position, float currentHealth, float maxHealth) noexcept;
	virtual ~Healthbar() = default;

	void setCurrentHealth(float currentHealth, float maxHealth);

	void scale() override;
	void update() override;
	void render() override;
};

