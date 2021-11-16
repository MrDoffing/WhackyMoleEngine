#pragma once
#include "SceneItem.h"
#include "_UIWidgets.h"

class StationLocaliser : public SceneItem
{
private:
	// Localiser Settings
	const float m_edgeOffset = 0.15f; // arrows offset to the edge
	const float2 m_scaleDistanceRange = float2(1, 15); // distance units to scale from min to max for icons
	const float2 m_stationIcon_scaleRange = float2(0.05f, 0.3f); // min max scale for station icons
	const float2 m_arrowIcon_scaleRange = float2(0.3f, 0.7f); // min max scale for arrow icons // 0.5, 1.4
	const float m_baseAlpha = 0.35f; // maximum alpha value in animation
	const float m_timeStartFade = 0.2f; // fade in time in seconds
	const float m_timeVisible = 1.f; // visible time in seconds
	const float m_timeEndFade = 0.3f; // fade out time in seconds

	// Animation Variables
	bool m_active = false;
	float m_timer = 0; // tracks animation
	float m_iconAlpha = 0.f; // tracks icons alpha

	// Icons
	SVGLoader m_arrow;
	SVGLoader m_deposit;
	//Image m_arrow;
	//Image m_stationIcon;

private:

	void drawStationIcon(float2 position, float scale, float alpha);
	void drawArrowIcon(float2 position, float rotation, float scale, float alpha);

public:

	void update(double dt);
	void drawUI();

	StationLocaliser();
};

