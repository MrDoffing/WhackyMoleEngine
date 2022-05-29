#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Sound.h"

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
	LobbyPlayer m_playerNames[8]; //Set a maximum number of players?
	void nullifyPlayerNamesAndReady();
	std::shared_ptr<Button> m_readyButton;
	std::unique_ptr<Input> m_nameInput;
	Cursor m_mouse;

	std::shared_ptr<Text> m_countDown;
	Sound m_countDownSound;
	Sound m_countDownEndSound;
	int m_number = 10;

	std::unique_ptr<Image> m_loadingImage;
	std::unique_ptr<Text> m_loadingText;

	std::unique_ptr<Image> m_blackImage;

	// Lobby settings
	std::shared_ptr<Button> m_showSettings;
	bool m_showLobbySettings = false;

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
		WormCount,
		SliderMax
	};

	GameRuleSlider m_gameRuleSliders[GameRuleSliderTypes::SliderMax];

	enum FlipThroughTypes
	{
		MineralDensity,
		MapSize,
		HotSpotFreq,
		PowerUpFreq,
		FlipThroughTypesMax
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

	std::wstring m_dropDownTypeOptions[FlipThroughTypesMax][DropDownOptionsMax];

	const int m_options[FlipThroughTypesMax][DropDownOptionsMax] = {
	0,	8,	16,	32,	64, //Mineral density
	3,	10,	20,	30,	40, //Map size
	0,	300,60,	30,	15, //Hot spot frequency (interval)
	0,	60,	8,	2,	1 // Power up frequency (threshold)
	};

	struct FlipThroughOptions
	{
		std::shared_ptr<Text> optionText;
		std::shared_ptr<PlainSquare> optionBackground;
		std::shared_ptr<Text> optionTitle;
		std::shared_ptr<Button> leftButton;
		std::shared_ptr<Button> rightButton;

		bool renderExplainer = false;
		std::shared_ptr<Button> ruleExplainerButton;
		std::shared_ptr<Text> ruleExplainer;
		std::shared_ptr<PlainSquare> ruleExplainerBackground;
		int explainerBackgroundWidth = 150;
		int explainerBackgroundHeight = 50;

		std::vector<std::wstring> optionStrings;
		int vectorIndex = 0;

		FlipThroughOptions()
		{
			std::shared_ptr<TextFormat> optionsTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 18.0f);
			std::shared_ptr<TextFormat> titleFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 21.0f);
			std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
			std::shared_ptr<TextFormat> explainerTextFormat = std::make_shared<TextFormat>(L"Blogger Sans", 18.0f);

			buttonFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);
			titleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);
			optionsTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);
			explainerTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_CENTER);

			buttonFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			titleFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
			optionsTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			explainerTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

			optionText = std::make_shared<Text>(GridPosition(), optionsTextFormat, L"Text");
			optionBackground = std::make_shared<PlainSquare>(GridPosition());
			optionTitle = std::make_shared<Text>(GridPosition(), titleFormat, L"Title");
			leftButton = std::make_shared<Button>(GridPosition(), buttonFormat, L"«");
			rightButton = std::make_shared<Button>(GridPosition(), buttonFormat, L"»");
			ruleExplainerButton = std::make_shared<Button>(GridPosition(), explainerTextFormat, L"", 10.0f);
			ruleExplainer = std::make_shared<Text>(GridPosition(), explainerTextFormat, L"Explaination");
			ruleExplainerBackground = std::make_shared<PlainSquare>(GridPosition());

			optionBackground->setRoundness(5.0f);
			ruleExplainerBackground->setRoundness(5.0f);
		}

		void move(int gridx, int gridy)
		{
			const int width = 150;
			const int height = 30;
			const int buttonPadding = 5;

			optionText->setGridPosition(GridPosition(GRID_X(gridx), GRID_Y(gridy), width, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			optionBackground->setGridPosition(GridPosition(GRID_X(gridx), GRID_Y(gridy), width, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			optionTitle->setGridPosition(GridPosition(GRID_X(gridx), GRID_Y(gridy + 1), width, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			leftButton->setGridPosition(GridPosition(GRID_X(gridx - 2), GRID_Y(gridy), height + buttonPadding, height + buttonPadding, GRID_POSITION_TYPE::BOTTOM_LEFT));
			rightButton->setGridPosition(GridPosition(GRID_X(gridx + 7), GRID_Y(gridy), height + buttonPadding, height + buttonPadding, GRID_POSITION_TYPE::BOTTOM_LEFT));
			ruleExplainerButton->setGridPosition(GridPosition(GRID_X(gridx), GRID_Y(gridy + 1), width, height, GRID_POSITION_TYPE::BOTTOM_LEFT));
			ruleExplainer->setGridPosition(GridPosition(GRID_X(gridx + 8), GRID_Y(gridy + 1), float(explainerBackgroundWidth), float(explainerBackgroundHeight), GRID_POSITION_TYPE::BOTTOM_LEFT));
			ruleExplainerBackground->setGridPosition(GridPosition(GRID_X(gridx + 8), GRID_Y(gridy + 1), float(explainerBackgroundWidth), float(explainerBackgroundHeight), GRID_POSITION_TYPE::BOTTOM_LEFT));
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
			if (ruleExplainerButton->checkMouseHover())
			{
				renderExplainer = true;
			}
			else
			{
				renderExplainer = false;
			}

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
			if (renderExplainer)
			{
				ruleExplainerBackground->render();
				ruleExplainer->render();
			}
		}

		void setExplaination(std::wstring text, int width, int height) 
		{
			ruleExplainer->setText(text);

			explainerBackgroundWidth = width;
			explainerBackgroundHeight = height;
		}
	};

	FlipThroughOptions m_flipThroughOptions[FlipThroughTypes::FlipThroughTypesMax];

	int m_currentFlipThroughSetOption[FlipThroughTypesMax] = { 0,0,0,0 }; //Currently not in use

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
	const int m_standardWormCount = 1;

	void syncFlipThroughSetting(FlipThroughTypes type, int newSetting);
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
