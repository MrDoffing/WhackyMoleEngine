#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "IpAddress.h"
#include "ConfirmationPopup.h"
#include "GroupMatchmakingWidget.h"
#include "SoundEntity.h"

#include "ScreenFlash.h"

// UI examples to showcase how they work
class StartUIState : public StateItem, public CommonMenuFoundation
{
private:
	LeaderboardHandle m_leaderboardHandle = 0;
	//Logo
	std::shared_ptr<SVGLoader> m_mineralMadness;
	std::shared_ptr<SVGLoader> m_fuse;
	std::shared_ptr<SVGLoader> m_sparkleBomb;
	std::shared_ptr<SVGLoader> m_sparkleM;
	std::shared_ptr<SVGLoader> m_sparkleE;
	float m_titleAnimationTimer = 0;

	//TEST
	std::shared_ptr<Image> UITest;
	//TEST

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIButton> m_playButton;
	std::shared_ptr<UIButton> m_sandboxButton;
	std::shared_ptr<UIButton> m_tutorialButton;
	std::shared_ptr<UIButton> m_settingsButton;
	std::shared_ptr<UIButton> m_creditsButton;
	std::shared_ptr<UIButton> m_exitButton;
	bool m_leftStickinUse;

	//Messageboard
	float m_messageAnimationTimer = 0;
	float m_messageAnimationSpeed = 2.0f;
	float m_messageClickAnimationSpeed = 2.0f;
	std::shared_ptr<SVGLoader> m_plank;
	std::shared_ptr<SVGLoader> m_pole;
	std::shared_ptr<SVGLoader> m_screw;
	std::shared_ptr<Text> m_message;
	SoundEntity m_messageboardHit;

	//Join our discord
	std::shared_ptr<SVGLoader> m_discord;
	std::unique_ptr<Button> m_discordButton;

	std::unique_ptr<Button> m_testingStateButton;
	std::unique_ptr<Button> m_editorStateButton;
	//std::unique_ptr<Button> m_feedbackButton;

	std::unique_ptr<ConfirmationPopup> m_feedbackPopup;
	std::unique_ptr<ConfirmationPopup> m_tutorialPopup;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	std::unique_ptr<Input> m_ipInput;

	bool m_loadSandbox = false;

	int m_selectedButton = -1;

	void updateHover();
	void updateTitleAnimation(float dt);
	void updateMessageboardAnimation(float dt);
public:
	StartUIState();
	~StartUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};