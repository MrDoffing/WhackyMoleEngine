#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "IpAddress.h"
#include "ConfirmationPopup.h"
#include "GroupMatchmakingWidget.h"
#include "MineralMadnessLogo.h"
#include "WoodenSign.h"

// Separate container class to handle the start menu UI logic
class StartUI : public UIComponent {
private:
	//const float2 m_buttonSize = float2(445.0f, 60.0f);
	const float m_buttonHeight = 60.0f;
	const float m_buttonTextPadding = 50.0f;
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

	float findLargestButtonWidth();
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
		EMPTY,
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
	std::shared_ptr<MineralMadnessLogo> m_mineralMadnessLogo;
	std::shared_ptr<WoodenSign> m_woodenSign;
	std::unique_ptr<StartUI> m_startUI;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	//TEST
	std::shared_ptr<Image> UITest;
	//TEST

	std::shared_ptr<UIGroup> m_root;

	//Join our discord
	std::shared_ptr<SVGLoader> m_discord;
	std::unique_ptr<Button> m_discordButton;

	std::unique_ptr<ConfirmationPopup> m_feedbackPopup;
	std::unique_ptr<Input> m_ipInput;

	bool m_loadSandbox = false;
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