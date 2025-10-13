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
	const float m_buttonHeight = 60.0f;
	const float m_buttonTextPadding = 50.0f;
	const float m_buttonPadding = 30.0f;
	const float m_buttonShadow = 10.0f;
	const float m_buttonRoundness = 15.0f;
	const float m_buttonFontSize = 50.0f;

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<TextFormat> m_buttonTextFormat;

	std::shared_ptr<UIButton> m_playButton;
	std::shared_ptr<UIButton> m_arcadeButton;
	std::shared_ptr<UIButton> m_sandboxButton;
	std::shared_ptr<UIButton> m_howToPlayButton;
	std::shared_ptr<UIButton> m_settingsButton;
	std::shared_ptr<UIButton> m_creditsButton;
	std::shared_ptr<UIButton> m_discordButton;
	std::shared_ptr<UIButton> m_exitButton;

	//Join our discord
	const float2 m_discordSize = float2(126.6f, 96.0f);
	std::shared_ptr<SVGLoader> m_discord;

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
	// - - - - - - - - - - -
	float findLargestButtonWidth();
	void updateHover();
	void updateQuickplaySearching(float dt);
	void refreshUI() override;
public:
	StartUI() noexcept;
	virtual ~StartUI() = default;
	void update(float dt);

	enum StartMenuButtonType
	{
		Play,
		Arcade,
		Sandbox,
		HowToPlay,
		Settings,
		Credits,
		Discord,
		EMPTY,
		Exit,
		NR_OF_BUTTONS
	};

	void toggleSearch(bool search);
	void setPlayButtonText(std::wstring text);
	void stopMatchmakingIfActive();
	bool playButtonPressed();
	bool arcadeButtonPressed();
	bool sandboxButtonPressed();
	bool howToPlayButtonPressed();
	bool settingsButtonPressed();
	bool creditsButtonPressed();
	bool discordButtonPressed();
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