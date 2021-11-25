#pragma once
#include "_UIWidgets.h"
#include "SceneItem.h"

class BombWarningHandler : public SceneItem
{
private:
	std::unique_ptr<SVGLoader> m_bombIcon;
	float2 m_bombSize = float2(1.f) * 35.f;
	float m_bombTimer = 0;

	const float m_warningDistance = 1.6f;
	const float m_warningFadeOutDistance = 0.4f;
	const float2 m_scaleRange = float2(1.8f, 2.2f);
	const float2 m_alphaRange = float2(0.5f, 1.f);
	const float m_pulsesPerSecond = 4.f;

public:

	void update(double dt);
	void drawUI();

	BombWarningHandler();
};

