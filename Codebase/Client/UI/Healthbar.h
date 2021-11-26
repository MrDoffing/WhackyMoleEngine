#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/Text.h"

class Healthbar : public UIComponent
{
private:
	// The visual part
	D2D1_RECT_F m_health;
	D2D1_RECT_F m_heatlhBar;
	D2D1_RECT_F m_topBar;
	D2D1_RECT_F m_bottomBar;
	Text m_healthStatus;

	// The logic
	float m_currentPercentage;
	float m_maxHealth;
	float m_currentHealth;
	float m_barWidth;

	// The color
	Color m_healthColor;
	Color m_barColor;
	Color m_backgroundColor;

	float m_offset;
	float m_barSize;

	void updateHealth();
	void scale() override;
	void update() override;
	void draw() override;
public:
	Healthbar(GridPosition position, float maxHealth) noexcept;
	virtual ~Healthbar() = default;

	void setCurrentHealth(float currentHealth, float maxHealth);
};

