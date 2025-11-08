#pragma once
#include "_UIWidgets.h"

class Tutorial : public UIComponent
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
	enum Objective {
		mining,
		shards,
		grapple,
		scanner,
		botKill,
		deposit,
		done
	};
	Objective m_objective = Objective::mining;

	bool m_miningDone = false;
	bool m_shardsDone = false;
	bool m_grappleDone = false;
	bool m_scannerDone = false;
	bool m_botKillsDone = false;
	bool m_depositDone = false;

	bool m_stationActivated = false;
	bool m_botsActivated = false;

	TutorialObjective m_tutorialObjective;
	TutorialObjective m_tutorialCurrent;
	const int NR_OF_OBJECTIVES = 6;

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIGroup> m_tutorialGroup;
	std::shared_ptr<UIGroup> m_objectiveGroup;

	std::shared_ptr<TextFormat> m_objectiveFormat;
	std::shared_ptr<TextFormat> m_tutorialFormat;

	const float m_objectiveFontSize = 22.0f;
	const float m_tutorialFontSize = 56.0f;

	enum TutorialState {
		Tutorial_FadeIn,
		Tutorial_Visible,
		Tutorial_FadeOut,
		Tutorial_Hidden
	};
	TutorialState m_tutorialState = TutorialState::Tutorial_FadeIn;

	const float m_tutorialFadeTime = 1.f; // time in seconds the tip fade
	const float m_tutorialHiddenTime = 0.5f; // time in seconds the tip is invisible
	const float m_tutorialFadeOffset = 50.0f; // number of pixels the tip moves on fade animation
	const float m_animationLoop = 0.5f;
	float m_tutorialTimer = 0.0f;
	float m_tutorialOpacity = 0.0f;
	float m_tutorialAnimationOffset = 0.0f;
	float m_tutorialAnimation = 0.0f;

	float m_tutorialLength = 200.0f;
	const float m_inputWidth = 50.0f;
	const float m_tutorialHeight = 100.0f;
	const float m_tutorialPadding = 20.0f;
	const float m_tutorialOffset = 100.0f;
	const float m_inputOffset = 10.0f;
	std::shared_ptr<keyIcon> m_tutorialInput;
	std::shared_ptr<UIRectangle> m_textBackground;
	std::shared_ptr<Text> m_tutorialText;

	const float m_strikeThroughThickness = 2.5f;
	const float m_objectiveOffset = 30.0f;
	const float m_objectiveSpacing = 30.0f;
	const float m_checkboxSpacing = 25.0f;
	const float m_checkboxSize = 30.0f;
	const float m_checkboxOutline = 5.0f;
	std::vector<std::shared_ptr<UIRectangle>> m_checkbox;
	std::vector<std::shared_ptr<Text>> m_objectives;

	void markCompletedObjective(int objective, int nextObjective);
	void onEvent(const Event* e) override;
	void refreshUI() override;
public:
	Tutorial();
	virtual ~Tutorial() = default;

	void init();
	void update(float dt);
	void reloadLocalization();
};