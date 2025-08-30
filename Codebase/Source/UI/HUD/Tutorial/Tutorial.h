#pragma once
#include "_UIWidgets.h"

class Tutorial : public EventListener
{
private:
	struct TutorialObjective
	{
		int minedMinerals = 0;
		int shardPickups = 0;
		double grappleTime = 0;
		double scannerTime = 0;
		int depositMinerals = 0;
		int botKills = 0;
	};
	
	//There is definitely a better way to do this
	bool m_miningDone = false;
	bool m_shardsDone = false;
	bool m_grappleDone = false;
	bool m_scannerDone = false;
	bool m_botKillsDone = false;

	bool m_stationActivated = false;
	bool m_botsActivated = false;

	TutorialObjective m_tutorialObjective;
	TutorialObjective m_tutorialCurrent;

	std::unique_ptr<Text> m_tutorialText;
	std::unique_ptr<Text> m_currentObjectiveText;
	std::unique_ptr<Checkbox> m_mineBox;
	std::unique_ptr<Checkbox> m_shardBox;
	std::unique_ptr<Checkbox> m_grappleBox;
	std::unique_ptr<Checkbox> m_scannerBox;
	std::unique_ptr<Checkbox> m_depositBox;
	std::unique_ptr<Checkbox> m_botKillBox;

	void onEvent(const Event* e) override;

public:
	Tutorial();
	~Tutorial();

	void init();
	void update(double dt);
	void drawUI();
};