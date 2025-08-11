#pragma once
#include "SceneItem.h"
#include "_UIWidgets.h"

class StationLocaliser : public SceneItem
{
private:
	// Localiser Settings
	const float m_outOfFrustumIconEdgeOffset = 0.43f;
	const float m_edgeOffset = 0.15f; // arrows offset to the edge
	const float2 m_scaleDistanceRange = float2(1, 15); // distance units to scale from min to max for icons
	const float2 m_stationIcon_scaleRange = float2(0.12f, 0.35f); // min max scale for station icons
	const float m_baseAlpha = 0.8f; // maximum alpha value in animation
	const float m_timeStartFade = 0.2f; // fade in time in seconds
	const float m_timeEndFade = 0.5f; // fade out time in seconds

	// Animation Variables
	float m_timer = 0; // tracks animation
	float m_iconAlpha = 0.f; // tracks icons alpha

	// Separate variables for hotspot icons to show them indepentendtly after new hotspot spawns
	const float m_hotspotVisibilityDuration = 3.5f;
	float m_hotspotIconAlpha = 0.f;
	float m_hotspotTimerFade = 0.f;
	float m_hotspotTimer = m_hotspotVisibilityDuration;
	float m_backgroundScaleFactor = 1.0f;
	float m_backgroundAlphaFactor = 1.0f;

	// Station flash
	const float m_stationVisibilityDuration = 3.5f;
	struct StationFlash {
		//int stationId = -1;
		float iconAlpha = 0.f;
		float timerFade = 0.f;
		float timer = 0.f;
		float backgroundScaleFactor = 1.0f;
		float backgroundAlphaFactor = 1.0f;
		std::shared_ptr<Text> inventoryText;
	};
	//std::vector<StationFlash> m_stationIcons;
	std::map<int, StationFlash> m_stationIcons;

	
	
	// Icons
	SVGLoader m_arrow;
	std::vector<SVGLoader> m_icons;
	SVGLoader m_iconBackground;

private:

	void drawIcon(SVGLoader& svgIcon, float2 position, float rotation, float scale, float alpha);

	void drawStationIcon(float2 position, float scale, float alpha, int index);
	void drawArrowIcon(float2 position, float rotation, float scale, float alpha);


public:

	void update(double dt);
	void showHotspots();
	void showStation(int stationId);

	void drawUI();

	StationLocaliser();
};

