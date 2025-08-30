#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"

class TutorialUIState : public StateItem, public CommonMenuFoundation
{
private:

	std::shared_ptr<UIGroup> m_root;
	//Logo
	std::shared_ptr<SVGLoader> m_mineralMadness;
	std::shared_ptr<SVGLoader> m_fuse;
	std::shared_ptr<SVGLoader> m_sparkleBomb;
	std::shared_ptr<SVGLoader> m_sparkleM;
	std::shared_ptr<SVGLoader> m_sparkleE;
	float m_titleAnimationTimer = 0;

	std::shared_ptr<Text> m_startText;

	double m_startTimer = 0.0;
	double m_zoomDuration = 1.0;
	double m_textFadeInTime = 0.5;

	void updateTitleAnimation(double dt);
	void updateTitleZoomIn();

public:
	TutorialUIState();
	~TutorialUIState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};
