#pragma once
#include "UIComponent.h"
#include "SceneItem.h"

class EnemyHealthBar : public UIComponent
{
private:
	D2D1_RECT_F m_backgroundBar;
	D2D1_RECT_F m_healthBar;
	D2D1_RECT_F m_oldHealthBar;	// should be enough with one. maybe want array and multiple ones if to slow to dissapear/damage too quick. is it better to expand old bar or have multiple bars for more instanced of damage?

	Color m_backgroundColor;
	Color m_healthColor;
	Color m_oldHealthColor;

	float m_currentHealthPercentage = 1.f;	// from 0 to 1
	float m_oldHealthPercentage = 1.f;
	float m_animationTimer = 0.f;
	float m_animationTimerDuration = 0.5f;

	void refreshUI() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
	float getBarPosition(float percentage);	// get lerped position between m_background right and left, based on health
public:
	EnemyHealthBar();
	void updateAnimation(float dt);
	void setHealth(float healthPercentage);
	void updateBarSizes();
};

class EnemyHealthbarRenderer : public SceneItem
{
private:
	std::map<ClientID /* clientId */, std::shared_ptr<EnemyHealthBar>> m_healthBars;	// map in case event based updates later

	void updateHealthBars();
	bool isOccluded(float3 position);
public:
	EnemyHealthbarRenderer();

	void initHealthBars();
	void update(float dt);
	void draw();
};