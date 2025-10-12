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
	std::shared_ptr<UIButton> m_arcadeButton;
	std::shared_ptr<UIButton> m_sandboxButton;

	// Quickplay searching UI (mirrors QuickplayUIState)
	std::shared_ptr<UIGroup> m_searchingSection;
	std::shared_ptr<UIGroup> m_searching_animGroup;
	std::shared_ptr<Text> m_searching_text;
	float m_searchAnimtimer = 0.f;
	bool m_inMatchmaking = false;
	// Cached layout metrics for button spacing so we can shift rows when searching
	float2 m_quickplayButtonSize = float2(0.f, 0.f);
	float m_quickplayButtonPadding = 0.f;
	bool m_quickplayButtonsShifted = false;
	// Animated Y-offset for the arcade button row when showing the searching section
	float m_arcadeButtonY = 0.f;
	float m_arcadeButtonYTarget = 0.f;
	// Searching spinner (reuses lobby color picker visuals/behaviour)
	struct SearchSpinnerShard
	{
		std::shared_ptr<UIGroup> shardGroup;
		std::shared_ptr<UIGroup> partGroup;
		std::shared_ptr<UIShape> boundingBox;
		std::shared_ptr<UIEllipse> highlight;
		std::shared_ptr<UIShape> partTop;
		std::shared_ptr<UIShape> partLeft;
		std::shared_ptr<UIShape> partRight;
		float highlightOpacity = 0.f;
		float vel = 0.f;
		float pos = 0.f;
	};
	std::vector<SearchSpinnerShard> m_searchSpinnerShards;
	float m_searchSpinnerHoverT = 0.f;
	std::shared_ptr<UIButton> m_howToPlayButton;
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

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	std::unique_ptr<Input> m_ipInput;

	bool m_loadSandbox = false;

	int m_selectedButton = -1;

	void updateHover();
	void updateTitleAnimation(float dt);
	void updateMessageboardAnimation(float dt);
	void stopMatchmakingIfActive();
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