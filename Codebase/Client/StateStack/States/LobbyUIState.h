#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class LobbyUIState : public StateItem
{
private:
	struct LobbyPlayer
	{
		std::shared_ptr<Checkbox> m_playerReady;
		std::shared_ptr<PlainSquare> m_color;
	};

	std::unique_ptr<Image> m_background;

	// Drawables
	std::shared_ptr<Button> m_backButton;
	std::shared_ptr<Text> m_lobbyName;
	std::shared_ptr<Text> m_countDown;
	LobbyPlayer m_playerNames[8]; //Set a maximum number of players?
	void nullifyPlayerNamesAndReady();
	std::shared_ptr<Button> m_readyButton;
	std::unique_ptr<Input> m_nameInput;
	MouseIcon m_mouse;

	std::unique_ptr<Image> m_loadingImage;
	std::unique_ptr<Text> m_loadingText;

	// Lobby settings
	std::shared_ptr<Button> m_showSettings;
	
	struct GameRuleSlider
	{
		std::shared_ptr<Slider> ruleSlider;
		std::shared_ptr<Text> ruleDescriptor;
		std::shared_ptr<Button> ruleExplainerButton;
		std::shared_ptr<Text> ruleExplainer;
		std::shared_ptr<PlainSquare> ruleExplainerBackground;
		bool hovering = false;
	};

	enum GameRuleSliderTypes
	{
		GameTime,
		PointsToWin,
		SliderMax
	};

	GameRuleSlider m_gameRuleSliders[GameRuleSliderTypes::SliderMax];

	enum DropDownTypes
	{
		MineralDensity,
		MapSize,
		HotSpotFreq,
		PowerUpFreq,
		DropDownMax
	};
	enum DropDownOptions
	{
		Lowest,
		Low,
		Medium,
		High,
		Highest,
		DropDownOptionsMax
	};
	std::shared_ptr< DropDownSelection> m_dropDownOptions[DropDownTypes::DropDownMax];

	std::shared_ptr<Text> m_seedOption;
	std::unique_ptr<Input> m_seedInput;

	std::shared_ptr<Button> m_resetOption;

	std::shared_ptr<Text> m_teamsDescriptor;
	std::shared_ptr<Checkbox> m_teamsCheck;

	std::shared_ptr<Text> m_setColorText;
	std::shared_ptr<Button> m_toggleColorOptions;
	std::vector<std::shared_ptr<Button>> m_colorOptions;
	bool showColorOptions = false;

	const float m_standardGameTime = 10.f;
	const float m_standardPointsToWin = 100.f;
	const float m_standardMineralDensity = 80.0f;
	const float m_standardMapSize = 20.f;

public:
	LobbyUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

//Should include:
// * Lobby name
// * Chat window
// * Player information
//		* names
//		* colours
//		* ready status
//		* ping
// * Back button
// * Settings button
