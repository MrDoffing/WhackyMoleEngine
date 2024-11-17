#pragma once
#include "_UIWidgets.h"
#include "SceneItem.h"

class BombWarningHandler : public SceneItem
{
private:
	std::unique_ptr<SVGLoader> m_bombIcon;
	std::unique_ptr<SVGLoader> m_nukeIcon;
	float2 m_bombSize = float2(1.f) * 35.f;
	float2 m_nukeSize = float2(1.f) * 75.f;
	float m_bombTimer = 0;

	const float m_bombWarningDistance = 1.6f;
	const float m_nukeWarningDistance = 2.5f;
	const float m_warningFadeOutDistance = 0.4f;
	const float2 m_scaleRange = float2(1.8f, 2.2f);
	const float2 m_alphaRange = float2(0.5f, 1.f);
	const float m_pulsesPerSecond = 4.f;

	void drawBombWarningsUI();
	void drawNukeWarningsUI();

public:

	void update(double dt);
	void drawUI();

	BombWarningHandler();
};

