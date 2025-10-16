#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "MineralMadnessLogo.h"
#include "CommonMenuFoundation.h"

class TutorialUIState : public StateItem, public CommonMenuFoundation
{
private:

	std::shared_ptr<UIGroup> m_root;
	//Logo
	std::shared_ptr<MineralMadnessLogo> m_mineralMadnessLogo;

	std::shared_ptr<Text> m_startText;

	const float m_fontSize = 56.0f;
	const float m_textPadding = 50.0f;

	double m_startTimer = 0.0;
	double m_zoomDuration = 1.0;
	double m_textFadeInTime = 0.5;
public:
	TutorialUIState();
	~TutorialUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};
