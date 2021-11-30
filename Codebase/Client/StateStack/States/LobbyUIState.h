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

	std::wstring m_dropDownTypeOptions[DropDownMax][DropDownOptionsMax];
	
	const int m_options[DropDownMax][DropDownOptionsMax] = {
	0,	80, 160, 240,320,
	3,	10, 20, 30,	40,
	0,	1,	2,	3,	4,
	0,	1,	2,	3,	4
	};

	struct FlipThroughOptions
	{
		std::shared_ptr<Text> optionText;
		std::shared_ptr<PlainSquare> optionBackground;
		std::shared_ptr<Text> optionTitle;
		std::shared_ptr<Button> leftButton;
		std::shared_ptr<Button> rightButton;
		std::vector<std::wstring> optionStrings;
		int vectorIndex = 0;

		FlipThroughOptions()
		{
			std::shared_ptr<TextFormat> optionsTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
			std::shared_ptr<TextFormat> titleFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
			std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);

			buttonFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);
			titleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);
			optionsTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);

			optionText = std::make_shared<Text>(GridPosition(), optionsTextFormat, L"Text");
			optionBackground = std::make_shared<PlainSquare>(GridPosition());
			optionTitle = std::make_shared<Text>(GridPosition(), titleFormat, L"Title");
			leftButton = std::make_shared<Button>(GridPosition(), buttonFormat, L"«");
			rightButton = std::make_shared<Button>(GridPosition(), buttonFormat, L"»");

			optionBackground->setRoundness(5.0f);
		}

		void move(int gridx, int gridy)
		{
			const int width = 150;
			const int height = 30;

			optionText->setGridPosition(GridPosition(GRID_X(gridx), GRID_Y(gridy), width, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			optionBackground->setGridPosition(GridPosition(GRID_X(gridx), GRID_Y(gridy), width, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			optionTitle->setGridPosition(GridPosition(GRID_X(gridx), GRID_Y(gridy + 1), width, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			leftButton->setGridPosition(GridPosition(GRID_X(gridx - 3), GRID_Y(gridy), 50.f, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			rightButton->setGridPosition(GridPosition(GRID_X(gridx + 7), GRID_Y(gridy), 50.f, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
		}

		void flipRight()
		{
			//Update index
			vectorIndex = int(vectorIndex + 1) % int(optionStrings.size());

			//Update text
			optionText->setText(optionStrings.at(vectorIndex));
		}
		void flipLeft()
		{
			//Update index
			vectorIndex = (vectorIndex - 1);
			if (vectorIndex < 0)
			{
				vectorIndex = int(optionStrings.size()) - 1;
			}

			//Update text
			optionText->setText(optionStrings.at(vectorIndex));
		}

		bool update()
		{
			bool changed = false;
			if (rightButton->checkMouseClick())
			{
				flipRight();
				changed = true;
			}
			else if (leftButton->checkMouseClick())
			{
				flipLeft();
				changed = true;
			}
			return changed;
		}

		void render()
		{
			optionBackground->render();
			optionText->render();
			optionTitle->render();
			leftButton->render();
			rightButton->render();
		}
	};

	FlipThroughOptions m_flipThroughOptions[DropDownTypes::DropDownMax];

	int m_currentSetOption[DropDownMax] = { 0,0,0,0 }; //Currently not in use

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

	void syncFlipThroughSetting(DropDownTypes type, int newSetting);
	bool isNumber(const std::wstring& str);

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
