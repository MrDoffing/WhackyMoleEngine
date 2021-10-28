#pragma once
#include "SceneItem.h"
#include "_UIWidgets.h"

class StationLocaliser : public SceneItem
{
private:
	// Localiser Settings
	const float m_edgeOffset = 0.15f;
	const float2 m_scaleDistanceRange = float2(1, 15);
	const float2 m_stationIcon_scaleRange = float2(1, 2.5f);
	const float2 m_arrowIcon_scaleRange = float2(0.5f, 1.4f);
	const float m_baseAlpha = 0.35f;

	// Animation Variables
	bool m_active = false;
	float m_timer = 0;
	float m_timeOpaque = 3.f;
	float m_timeFade = 1.f;
	float m_iconAlpha = 0.f;

	// Icons
	Arrow m_arrow;
	DepositIcon m_stationIcon;

private:

	void drawStationIcon(float2 position, float scale, float alpha);
	void drawArrowIcon(float2 position, float rotation, float scale, float alpha);

public:

	void update(double dt);
	void drawUI();

	StationLocaliser();
};

