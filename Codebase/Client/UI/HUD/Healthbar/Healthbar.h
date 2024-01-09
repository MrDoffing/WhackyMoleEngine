#pragma once
#include "UIComponent.h"
#include "Text.h"

class Healthbar : public UIComponent
{
private:
	// The visual part
	D2D1_RECT_F m_health;		// Represents current health
	D2D1_RECT_F m_oldHealth;	// Represents faded health when taking damage
	D2D1_RECT_F m_healthBar;	// Represents the dark background. Used as measure for full healthbar
	D2D1_RECT_F m_topBar;		// Decorative
	D2D1_RECT_F m_bottomBar;
	Text m_healthText;

	// The logic
	float m_currentPercentage;
	float m_maxHealth;
	float m_currentHealth;
	float m_barWidth;

	// Health decrease animation
	float m_damageStart = 0.0f;
	bool m_startTimer = false;
	double m_timer = 0.0;		

	// Regen timer	
	D2D1_RECT_F m_regenBar;		// Represents cooldown for HP to start regen
	double m_regenTimer = 0.f;
	const double m_regenCooldown = 6.f; // For prototype. Consider setting value from player client to get accurate value if changed.	todo	

	// The color
	Color m_healthColor;
	Color m_barColor;
	Color m_backgroundColor;
	Color m_regenBarColor;

	float m_offset;
	float m_barSize;

	void updateHealth();
	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;

	// Not really used but maybe later for some effects?
	void onTakeDamage();
	void onFullHealth();
	void onDeath();
public:
	Healthbar(GridPosition position, float maxHealth) noexcept;
	virtual ~Healthbar() = default;

	void setCurrentHealth(float currentHealth, float maxHealth);
	void updateAnimation(double dt);
};
