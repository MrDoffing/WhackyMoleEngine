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
	std::unique_ptr<Checkbox> m_mineBox;
	std::unique_ptr<Checkbox> m_shardBox;
	std::unique_ptr<Checkbox> m_grappleBox;
	std::unique_ptr<Checkbox> m_scannerBox;
	std::unique_ptr<Checkbox> m_depositBox;

	void onEvent(const Event* e) override;

public:
	Tutorial();
	~Tutorial();

	void init();
	void update(double dt);
	void drawUI();
};