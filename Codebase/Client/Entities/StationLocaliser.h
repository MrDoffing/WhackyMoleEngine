#pragma once
#include "SceneItem.h"
#include "_UIWidgets.h"

class StationLocaliser : public SceneItem
{
private:
	// Localiser Settings
	const float m_edgeOffset = 0.15f; // arrows offset to the edge
	const float2 m_scaleDistanceRange = float2(1, 15); // distance units to scale from min to max for icons
	const float2 m_stationIcon_scaleRange = float2(0.12f, 0.35f); // min max scale for station icons
	const float m_baseAlpha = 0.65f; // maximum alpha value in animation
	const float m_timeStartFade = 0.2f; // fade in time in seconds
	const float m_timeVisible = 1.f; // visible time in seconds
	const float m_timeEndFade = 0.3f; // fade out time in seconds

	// Animation Variables
	bool m_active = false;
	float m_timer = 0; // tracks animation
	float m_iconAlpha = 0.f; // tracks icons alpha

	// Icons
	SVGLoader m_arrow;
	std::vector<SVGLoader> m_icons;

private:

	void drawIcon(SVGLoader& svgIcon, float2 position, float rotation, float scale, float alpha);

	void drawStationIcon(float2 position, float scale, float alpha, int index);
	void drawArrowIcon(float2 position, float rotation, float scale, float alpha);


public:

	void update(double dt);

	void drawUI();

	StationLocaliser();
};

