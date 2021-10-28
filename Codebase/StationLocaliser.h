#pragma once
#include "SceneItem.h"

class StationLocaliser : public SceneItem
{
private:
	const float m_edgeOffset = 0.15f;
	const float2 m_stationIcon_scaleRange = float2(0.01f, 0.1f);

private:

	void drawStationIcon(float2 position, float scale, float alpha);
	void drawArrowIcon(float2 position, float rotation, float scale, float alpha);

public:

	void drawUI();

	StationLocaliser();
};

