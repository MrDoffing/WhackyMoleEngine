#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "IpAddress.h"
#include "ConfirmationPopup.h"
#include "GroupMatchmakingWidget.h"
#include "SoundEntity.h"

// Separate container class to handle the start menu UI logic
class StartUI : public UIComponent {
private:
	const float2 m_buttonSize = float2(445.0f, 60.0f);
	const float m_buttonPadding = 30.0f;
	const float m_buttonShadow = 10.0f;
	const float m_buttonRoundness = 15.0f;
	const float m_buttonFontSize = 50.0f;

	int m_selectedButton = -1;
	bool m_stickInUse = false;

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<UIButton> m_playButton;
	std::shared_ptr<UIButton> m_sandboxButton;
	std::shared_ptr<UIButton> m_howToPlayButton;
	std::shared_ptr<UIButton> m_settingsButton;
	std::shared_ptr<UIButton> m_creditsButton;
	std::shared_ptr<UIButton> m_exitButton;

	void updateHover();
	void refreshUI() override;
public:
	StartUI() noexcept;
	virtual ~StartUI() = default;
	void update(float dt);

	enum StartMenuButtonType
	{
		Play,
		Sandbox,
		HowToPlay,
		Settings,
		Credits,
		Exit,
		NR_OF_BUTTONS
	};

	bool playButtonPressed();
	bool sandboxButtonPressed();
	bool howToPlayButtonPressed();
	bool settingsButtonPressed();
	bool creditsButtonPressed();
	bool exitButtonPressed();
};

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

	std::unique_ptr<StartUI> m_startUI;
	std::unique_ptr<ConfirmationPopup> m_feedbackPopup;
	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	std::unique_ptr<Input> m_ipInput;

	bool m_loadSandbox = false;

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