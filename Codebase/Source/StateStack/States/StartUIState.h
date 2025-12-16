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
class StartUI : public UIComponent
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
	const float m_buttonHeight = 60.0f;
	const float m_buttonTextPadding = 50.0f;
	const float m_buttonPadding = 30.0f;
	const float m_buttonShadow = 10.0f;
	const float m_buttonRoundness = 15.0f;
	const float m_buttonFontSize = 50.0f;

	std::shared_ptr<UIGroup> m_root;
	std::shared_ptr<UIGroup> m_animatedButtonGroup;
	// Animated Y-offset for the arcade button row when showing the searching section
	float m_startingAnimationY = 0.0f;
	float m_currentAnimationY = 0.0f;
	float m_targetAnimationY = 0.0f;

	std::shared_ptr<UIGroup> m_searchingSection;
	std::shared_ptr<UIGroup> m_searching_animGroup;

	std::shared_ptr<TextFormat> m_buttonTextFormat;

	std::shared_ptr<UIButton> m_playButton;
	std::shared_ptr<UIButton> m_arcadeButton;
	std::shared_ptr<UIButton> m_sandboxButton;
	std::shared_ptr<UIButton> m_howToPlayButton;
	std::shared_ptr<UIButton> m_creditsButton;
	std::shared_ptr<UIButton> m_discordButton;

	// Join our discord
	const float2 m_discordSize = float2(126.6f, 96.0f);
	std::shared_ptr<SVGLoader> m_discord;

	// Quickplay searching UI (mirrors QuickplayUIState)
	std::shared_ptr<TextFormat> m_searchingTextFormat;
	std::shared_ptr<Text> m_searching_text;
	const float m_searchingTextFont = 22.0f;
	float m_searchAnimtimer = 0.f;
	bool m_inMatchmaking = false;
	bool m_buttonsShifted = false;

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
	void createShards();
	float findLargestButtonWidth();
	void updateQuickplaySearching(float dt);
	void refreshUI() override;

public:
	StartUI() noexcept;
	virtual ~StartUI() = default;
	void update(float dt);
	void applyLocalizedTexts();

	enum StartMenuButtonType
	{
		Play,
		Arcade,
		Sandbox,
		HowToPlay,
		Credits,
		Discord,
		NR_OF_BUTTONS
	};

	const std::shared_ptr<UINode> getNeighbour(Neighbour neighbour) const override;
	bool setNeighbour(Neighbour neighbour, const std::shared_ptr<UINode> node) override;
	void toggleSearch(bool search);
	void setPlayButtonText(std::wstring text);
	void stopMatchmakingIfActive();
	bool playButtonPressed();
	bool arcadeButtonPressed();
	bool sandboxButtonPressed();
	bool howToPlayButtonPressed();
	bool creditsButtonPressed();
	bool discordButtonPressed();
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