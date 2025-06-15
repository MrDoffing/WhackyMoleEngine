#pragma once
#include "_UIWidgets.h"

class Tutorial : public EventListener
{
private:
	struct TutorialObjective
	{
		int minedMinerals = 0;
		int shardPickups = 0;
		double scannerTime = 0;
		double grappleTime = 0;
		int depositMinerals = 0;
	};
	
	bool m_stationActivated = false;
	TutorialObjective m_tutorialObjective;
	TutorialObjective m_tutorialCurrent;
	std::unique_ptr<Text> m_tutorialText;

	void onEvent(const Event* e) override;

public:
	Tutorial();
	~Tutorial();

	void init();
	void update(double dt);
	void drawUI();
};