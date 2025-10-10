#pragma once
#include "_UIWidgets.h"

class Tutorial : public EventListener, public UIComponent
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
	const int NR_OF_OBJECTIVES = 6;

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIGroup> m_tutorial;
	std::shared_ptr<UIGroup> m_objectives;

	std::shared_ptr<TextFormat> m_objectiveFormat;
	std::shared_ptr<TextFormat> m_tutorialFormat;

	const float m_objectiveFontSize = 18.0f;
	const float m_tutorialFontSize = 22.0f;

	const float m_tutorialHeight = 50.0f;
	const float m_tutorialPadding = 20.0f;
	const float m_tutorialOffset = 100.0f;
	const float m_inputOffset = 10.0f;
	std::shared_ptr<keyIcon> m_tutorialInput;
	std::shared_ptr<UIRectangle> m_textBackground;
	std::shared_ptr<Text> m_tutorialText;

	const float m_objectiveOffset = 30.0f;
	const float m_objectiveSpacing = 15.0f;
	const float m_checkboxSpacing = 10.0f;
	const float m_checkboxSize = 20.0f;
	std::vector<std::shared_ptr<UIRectangle>> m_checkbox;
	std::vector<std::shared_ptr<CustomText>> m_objective;

	float m_timer = 0.0f;
	const float m_fadeDuration = 1.0f;
	bool m_fadingIn = true;
	bool m_fadingOut = false;

	void onEvent(const Event* e) override;
	void refreshUI() override;
public:
	Tutorial();
	~Tutorial();

	void init();
	void update(float dt);
};