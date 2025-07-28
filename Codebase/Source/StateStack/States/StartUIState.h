#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "IpAddress.h"
#include "ConfirmationPopup.h"
//TEST
#include "ScoreboardUI.h"

// UI examples to showcase how they work
class StartUIState : public StateItem, public CommonMenuFoundation
{
private:
	//Logo
	std::shared_ptr<SVGLoader> m_mineralMadness;
	std::shared_ptr<SVGLoader> m_fuse;
	std::shared_ptr<SVGLoader> m_sparkleBomb;
	std::shared_ptr<SVGLoader> m_sparkleM;
	std::shared_ptr<SVGLoader> m_sparkleE;
	float m_titleAnimationTimer = 0;

	//TEST
	std::shared_ptr<Image> UITest;
	std::shared_ptr<ScoreboardUI> m_scoreboard;
	//TEST

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIButton> m_playButton;
	std::shared_ptr<UIButton> m_sandboxButton;
	std::shared_ptr<UIButton> m_tutorialButton;
	std::shared_ptr<UIButton> m_settingsButton;
	std::shared_ptr<UIButton> m_creditsButton;
	std::shared_ptr<UIButton> m_exitButton;
	bool m_leftStickinUse;


	std::unique_ptr<Button> m_testingStateButton;
	std::unique_ptr<Button> m_editorStateButton;
	//std::unique_ptr<Button> m_feedbackButton;

	std::unique_ptr<ConfirmationPopup> m_feedbackPopup;
	std::unique_ptr<ConfirmationPopup> m_tutorialPopup;

	std::unique_ptr<Input> m_ipInput;

	bool m_loadSandbox = false;

	std::shared_ptr<Notification> disconnectedPopup;
	int m_selectedButton = -1;

	void updateHover();
	void updateTitleAnimation(double dt);
public:
	StartUIState();
	~StartUIState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};