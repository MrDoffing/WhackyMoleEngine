#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "SoundEntity.h"
#include "NetworkUtility.h"
#include "CommonMenuFoundation.h"
#include "GamePadHandler.h"

#define MAX_PLAYER_COUNT 8

class LobbyUIState : public StateItem, public CommonMenuFoundation
{
private:

	std::shared_ptr<TextFormat> m_buttonFormat;
	std::shared_ptr<TextFormat> m_titleTextFormat;
	std::shared_ptr<TextFormat> m_generalTextFormat;
	std::shared_ptr<TextFormat> m_generalLargeTextFormat;
	std::shared_ptr<TextFormat> m_listTextFormat;
	std::shared_ptr<TextFormat> m_optionsTextFormat;
	std::shared_ptr<TextFormat> m_rulesTextFormat;
	std::shared_ptr<TextFormat> m_sliderFormat;

	const TeamColors m_teamColors;
	struct LobbyPlayer
	{
		ServerToClient::ReadySet readySet;
		std::shared_ptr<Text> m_playerName;
		std::shared_ptr<Checkbox> m_playerReady;
		std::shared_ptr<Button> m_color;
	};

	// Drawables
	std::shared_ptr<Button> m_backButton;
	std::shared_ptr<Text> m_lobbyName;
	LobbyPlayer m_playerNames[MAX_PLAYER_COUNT]; //Set a maximum number of players?
	std::shared_ptr<Button> m_readyButton;
	std::shared_ptr<SVGLoader> m_readyButtonSymbol;
	std::unique_ptr<Input> m_nameInput;

	std::shared_ptr<Text> m_countDown;
	SoundEntity m_countDownSound;
	SoundEntity m_countDownEndSound;
	int m_number = 10;

	std::unique_ptr<Image> m_loadingImage;
	std::unique_ptr<Text> m_loadingText;

	std::unique_ptr<Image> m_blackImage;

	// Lobby settings

	struct GameRuleSliderInfo {
		float2 sliderBoundaries;
		float defaultValue = 0;
		std::wstring title;
		std::wstring description;
	};
	class GameRuleSlider : public UIComponent
	{
	private:
		void scale() override {}
		void update() override {}
		void draw(const D2D1::Matrix3x2F& transform) override {}
	public:
		std::shared_ptr<Slider> ruleSlider;
		std::shared_ptr<Text> ruleDescriptor;
		std::shared_ptr<Button> ruleExplainerButton;
		std::shared_ptr<Text> ruleExplainer;
		std::shared_ptr<PlainSquare> ruleExplainerBackground;
		bool hovering = false;

		void set(const GameRuleSliderInfo& info) {
			ruleSlider->setSliderBoundries(info.sliderBoundaries.x, info.sliderBoundaries.y);
			ruleSlider->setCurrentValue(info.defaultValue);
			ruleDescriptor->setText(info.title);
			ruleExplainer->setText(info.description);
		}

		void updateInteraction() {
			ruleSlider->update();
			ruleDescriptor->update();
			hovering = ruleExplainerButton->checkMouseHover();
			ruleExplainerButton->update();
			ruleExplainerBackground->setVisibility(hovering);
			ruleExplainer->setVisibility(hovering);
		}

		GameRuleSlider() {
			std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
			std::shared_ptr<TextFormat> optionsTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
			std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
			std::shared_ptr<TextFormat> rulesTextFormat = std::make_shared<TextFormat>(L"Blogger Sans", 18.0f);
			std::shared_ptr<TextFormat> sliderFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 10.0f);
			optionsTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
			titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
			rulesTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

			float2 sliderSize(150.f, 20.f);
			float2 explainerSize(180, 50);
			float2 descriptorSize(200, 20);
			ruleSlider = std::make_shared<Slider>(GridPosition(float2(0, 0), sliderSize, HorAlign::Center, VerAlign::Center), optionsTextFormat, sliderFormat, L"");
			ruleDescriptor = std::make_shared<Text>(GridPosition(float2(0, -sliderSize.y / 2 - 5), descriptorSize, HorAlign::Center, VerAlign::Bottom), titleTextFormat, L"");
			ruleExplainerButton = std::make_shared<Button>(GridPosition(float2(0, -sliderSize.y / 2 - 5), descriptorSize, HorAlign::Center, VerAlign::Bottom), buttonFormat, L"", 10.0f);
			ruleExplainerBackground = std::make_shared<PlainSquare>(GridPosition(float2(sliderSize.x / 2 + 25, -20), explainerSize, HorAlign::Left, VerAlign::Center));
			ruleExplainer = std::make_shared<Text>(GridPosition(float2(sliderSize.x / 2 + 25, -20), float2(explainerSize.x, 50.f), HorAlign::Left, VerAlign::Center), rulesTextFormat, L"Explaination");

			ruleSlider->setShowHoverText(false);
			ruleExplainerBackground->setRoundness(5.0f);
			ruleExplainerBackground->setOutlineRender(false);

			UINode::addChild(ruleSlider);
			UINode::addChild(ruleDescriptor);
			UINode::addChild(ruleExplainerButton);
			UINode::addChild(ruleExplainerBackground);
			UINode::addChild(ruleExplainer);
		}
	};

	enum GameRuleSliderTypes
	{
		GameTime,
		PointsToWin,
		WormCount,
		SliderMax
	};

	std::shared_ptr<GameRuleSlider> m_gameRuleSliders[GameRuleSliderTypes::SliderMax];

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
		0,	6,	12,	24,	48, //Mineral density
		3,	10,	20,	30,	40, //Map size
		0,	300,60,	30,	15, //Hot spot frequency (interval)
		0,	60,	8,	2,	1 // Power up frequency (threshold)
	};

	class FlipThroughOptions : public UIComponent
	{
	private:
		void scale() override {}
		void update() override {}
		void draw(const D2D1::Matrix3x2F& transform) override {}
	public:
		std::shared_ptr<Text> optionText;
		std::shared_ptr<PlainSquare> optionBackground;
		std::shared_ptr<Text> optionTitle;
		std::shared_ptr<Button> leftButton;
		std::shared_ptr<Button> rightButton;

		std::shared_ptr<Button> ruleExplainerButton;
		std::shared_ptr<Text> ruleExplainer;
		std::shared_ptr<PlainSquare> ruleExplainerBackground;

		std::vector<std::wstring> optionStrings;
		int vectorIndex = 0;

		FlipThroughOptions(std::wstring explainerText, int explainerBackgroundWidth, int explainerBackgroundHeight)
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

			const int width = 150;
			const float2 flipButtonSize = float2(30, 30);
			const int height = 30;
			const int buttonPadding = 5;
			optionBackground = std::make_shared<PlainSquare>(GridPosition(float2(0, 0), float2(width, height)));
			optionText = std::make_shared<Text>(GridPosition(float2(0, 0), float2(width, height)), optionsTextFormat, L"None");
			optionTitle = std::make_shared<Text>(GridPosition(float2(0, -25), float2(width, height)), titleFormat, L"Title");
			leftButton = std::make_shared<Button>(GridPosition(float2(-width / 2 - 20, 0), float2(flipButtonSize.x + buttonPadding, flipButtonSize.y + buttonPadding)), buttonFormat, L"«");
			rightButton = std::make_shared<Button>(GridPosition(float2(width / 2 + 20, 0), float2(flipButtonSize.x + buttonPadding, flipButtonSize.y + buttonPadding)), buttonFormat, L"»");
			ruleExplainerButton = std::make_shared<Button>(GridPosition(float2(0, -25), float2(width, height)), explainerTextFormat, L"", 10.0f);
			ruleExplainerBackground = std::make_shared<PlainSquare>(GridPosition(float2(width / 2 + 20, -25), float2((float)explainerBackgroundWidth, (float)explainerBackgroundHeight), HorAlign::Left));
			ruleExplainer = std::make_shared<Text>(GridPosition(float2(width / 2 + 20, -25), float2((float)explainerBackgroundWidth, (float)explainerBackgroundHeight), HorAlign::Left), explainerTextFormat, explainerText);

			UINode::addChild(optionBackground);
			UINode::addChild(optionText);
			UINode::addChild(optionTitle);
			UINode::addChild(leftButton);
			UINode::addChild(rightButton);
			UINode::addChild(ruleExplainerButton);
			UINode::addChild(ruleExplainerBackground);
			UINode::addChild(ruleExplainer);

			optionBackground->setRoundness(5.0f);
			ruleExplainerBackground->setRoundness(5.0f);
		}

		void flipRight()
		{
			//Update index
			vectorIndex = (vectorIndex + 1) % (int)optionStrings.size();

			//Update text
			optionText->setText(optionStrings.at(vectorIndex));
		}
		void flipLeft()
		{
			//Update index
			vectorIndex--;
			if (vectorIndex < 0)
				vectorIndex = int(optionStrings.size()) - 1;

			//Update text
			optionText->setText(optionStrings.at(vectorIndex));
		}

		bool updateInteraction()
		{
			// show description
			if (ruleExplainerButton->checkMouseHover())
			{
				ruleExplainerBackground->setVisibility(true);
				ruleExplainer->setVisibility(true);
			}
			else
			{
				ruleExplainerBackground->setVisibility(false);
				ruleExplainer->setVisibility(false);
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
	};

	std::shared_ptr<FlipThroughOptions> m_flipThroughOptions[FlipThroughTypes::FlipThroughTypesMax];

	int m_currentFlipThroughSetOption[FlipThroughTypesMax] = { 0,0,0,0 }; //Currently not in use

	// Player List
	float2 m_playerListSectionPosition;
	float2 m_playerListSectionSize;
	std::shared_ptr<WindowPanel> m_playerListSection;
	std::shared_ptr<UIGroup> m_playerListSection_playerBackground;

	// Teams
	static const int MAX_TEAM_COUNT = 4;
	static const int MAX_TEAM_SIZE = 4;
	float2 m_teamListSectionSize;
	std::shared_ptr<WindowPanel> m_teamSections[MAX_TEAM_COUNT];
	std::vector<LobbyPlayer> m_teamPlayers[MAX_TEAM_COUNT];
	std::shared_ptr<Button> m_switchTeamButtons[MAX_TEAM_COUNT];

	// Player Queue
	std::shared_ptr<WindowPanel> m_playerQueueSection;
	class SpectatorListItem : public UIComponent {
	private:
		std::shared_ptr<UIGroup> group;
		std::shared_ptr<Text> text;
		std::shared_ptr<UIGroup> background;
	public:
		void setSelected(bool state) {
			background->setVisibility(state);
			text->setColor(state ? Color(0xf79617, 1.0f) : Color(0xffffff, 1.0f));
		}

		void setText(std::wstring str) {
			text->setText(str);
		}

		SpectatorListItem(GridPosition position, std::shared_ptr<TextFormat> textFormat) {
			setGridPosition(position);
			D2D1_RECT_F rect = getLocalRect();
			float2 rectSize(rect.right - rect.left, rect.bottom - rect.top);

			group = std::make_shared<UIGroup>();
			group->setTranslation(rect.left, rect.top);

			text = std::make_shared<Text>(GridPosition(float2(15, 0), rectSize, HorAlign::Left, VerAlign::Top), textFormat, L"");
			background = std::make_shared<UIGroup>();
			background->setTranslation(0, rectSize.y / 2);

			float2 backgroundSize(rectSize.x, rectSize.y * 2.f);
			float2 pos(0, 0);
			std::shared_ptr<PlainSquare> back1 = std::make_shared<PlainSquare>(GridPosition(pos, backgroundSize, HorAlign::Left, VerAlign::Center));
			back1->setColor(Color(0xffffff, 0.2f));
			background->addChild(back1);
			std::shared_ptr<PlainSquare> back2 = std::make_shared<PlainSquare>(GridPosition(pos, backgroundSize * float2(1.f, 0.8f), HorAlign::Left, VerAlign::Center));
			back2->setColor(Color(0xffffff, 0.1f));
			background->addChild(back2);

			setSelected(false);

			group->addChild(background);
			group->addChild(text);
			UINode::addChild(group);
		}
	};
	std::vector<std::shared_ptr<SpectatorListItem>> m_spectatorListItems;
	std::shared_ptr<ScrollableList> m_playerQueue_scrollableList;

	class ToolSelector : public UIComponent
	{
	private:
		std::shared_ptr<UIGroup> m_group;
		std::shared_ptr<Text> m_text;
		std::shared_ptr<UIRectangle> m_background;
		bool m_selected = false;
		bool m_hovered = false;

		void setHovered(bool state) {
			m_hovered = state;
			if (state) {
				m_text->setColor(UIPalette::CarrotOrange);
			}
			else {
				m_text->setColor(Color(float3::One, 1.f));
			}
		}

	public:

		void setSelected(bool state) {
			m_selected = state;
			if (state) {
				m_background->setSolidOutline(UIPalette::CarrotOrange, 3.f);
				m_background->setSolidFillColor(Color(float3(1.f), 0.2f));
			}
			else {
				m_background->setSolidOutline(Color(float3(1.f), 0.3f), 3.f);
				m_background->setSolidFillColor(Color(float3(1.f), 0.1f));
			}
		}
		bool getSelected() {
			return m_selected;
		}

		bool checkMouseClick() {
			bool hover = checkMouseIntersection();
			bool press = IO::get()->mouseReleased(IO::MouseButton::LEFT) || GP::getInstance()->gamePadReleased(GamePadButton::A);
			bool clicked = false;
			if (press && hover) {
				clicked = true;
			}
			if (m_hovered != hover)
				setHovered(hover);
			return clicked;
		}

		ToolSelector(GridPosition position, std::wstring text) {
			setGridPosition(position);
			D2D1_RECT_F rect = getLocalRect();
			float2 rectSize(rect.right - rect.left, rect.bottom - rect.top);

			m_group = std::make_shared<UIGroup>();
			m_group->setTranslation(rect.left, rect.top);

			m_background = std::make_shared<UIRectangle>(GridPosition(float2(), rectSize, HorAlign::Left, VerAlign::Top));
			m_background->setRoundness(5.f);

			std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 17.0f);
			textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
			textFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			m_text = std::make_shared<Text>(GridPosition(float2(), rectSize, HorAlign::Left, VerAlign::Top), textFormat, text);

			setSelected(false);
			setHovered(false);

			m_group->addChild(m_background);
			m_group->addChild(m_text);
			m_group->setSkew(float2(-5.f, 0));
			UINode::addChild(m_group);
		}
	};
	std::array<std::shared_ptr<ToolSelector>, (UINT8)ExplosionToolType::LENGTH> m_toolSelectors_explosion;
	std::array<std::shared_ptr<ToolSelector>, (UINT8)MeleeToolType::LENGTH> m_toolSelectors_melee;
	std::array<std::shared_ptr<ToolSelector>, (UINT8)MovementToolType::LENGTH> m_toolSelectors_movement;
	std::array<std::shared_ptr<ToolSelector>, (UINT8)ScannerToolType::LENGTH> m_toolSelectors_scanner;
	// Setup Tab
	enum class SetupTabSelection {
		MatchSettings,
		Loadout
	} m_setupTabSelection = SetupTabSelection::Loadout;
	bool m_setupTab_isOpen = false;
	float m_setupTab_anim_timer = 0;
	float m_setupTab_anim_duration = 0.4f;
	float2 m_setupTabSectionSize;
	std::shared_ptr<UIGroup> m_setupTabSection;

	std::shared_ptr<UIGroup> m_setupTabContent;
	std::shared_ptr<Button> m_setupTabButton;

	std::shared_ptr<UIGroup> m_loadoutTabContent;
	std::shared_ptr<Button> m_loadoutTabButton;

	std::shared_ptr<Button> m_addBotButton;
	std::shared_ptr<Checkbox> m_teamsCheck;

	std::shared_ptr<Text> m_seedOption;
	std::shared_ptr<Input> m_seedInput;
	std::shared_ptr<Button> m_resetOption;

	//Controller selector stuff
	std::shared_ptr<PlainSquare> m_explosionRect;
	std::shared_ptr<PlainSquare> m_meleeRect;
	std::shared_ptr<PlainSquare> m_movementRect;
	std::shared_ptr<PlainSquare> m_scannerRect;
	int m_selectedCategory = 0;

	// Color/Team Selection
	std::shared_ptr<PlainSquare> m_colorSelectionSection;
	std::vector<std::shared_ptr<Button>> m_colorOptions;
	bool showColorOptions = false;

	// Standard Settings
	const float m_standardGameTime = 10.f;
	const float m_standardPointsToWin = 100.f;
	const float m_standardMineralDensity = 80.0f;
	const float m_standardMapSize = 20.f;
	const int m_standardWormCount = 1;

	void syncFlipThroughSetting(FlipThroughTypes type, int newSetting);
	bool isNumber(const std::wstring& str);

	void setColorSelectionSectionPosition(ClientID clientId);
	void updatePlayerBackground(ClientID clientId);

	// Handle Lobby Player
	void updateLobbyPlayer(LobbyPlayer& lobbyPlayer, const ServerToClient::ReadySet& playerInfo, bool localPlayer);
	void resetLobbyPlayer(LobbyPlayer& lobbyPlayer);

	// Handle Setup Tabs
	void updateSetupTab_matchSettings(double dt);
	void updateSetupTab_loadout(double dt);

	// Tool Selectors
	// Update selectors. Returns true if tool was selected. 'toolIndex' contains selected index.
	template<size_t SIZE>
	bool updateToolSelectors(std::array<std::shared_ptr<ToolSelector>, SIZE>& selectors, size_t& selectedIndex);
	template<size_t SIZE>
	void selectInSelectors(std::array<std::shared_ptr<ToolSelector>, SIZE>& selectors, size_t index);
	template<size_t SIZE>
	int getSelected(std::array<std::shared_ptr<ToolSelector>, SIZE>& selectors);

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

template<size_t SIZE>
inline bool LobbyUIState::updateToolSelectors(std::array<std::shared_ptr<ToolSelector>, SIZE>& selectors, size_t& selectedIndex)
{
	bool selected = false;
	for (size_t i = 0; i < selectors.size(); i++)
	{
		std::shared_ptr<ToolSelector>& toolSel = selectors[i];
		if (toolSel->checkMouseClick()) {
			selected = true;
			selectedIndex = i;
		}
	}
	if (selected) {
		selectInSelectors(selectors, selectedIndex);
	}
	return selected;
}

template<size_t SIZE>
inline void LobbyUIState::selectInSelectors(std::array<std::shared_ptr<ToolSelector>, SIZE>& selectors, size_t index)
{
	// update selection on tools
	for (size_t i = 0; i < selectors.size(); i++)
	{
		bool isSelection = (i == index);
		selectors[i]->setSelected(isSelection);
	}
}

template<size_t SIZE>
inline int LobbyUIState::getSelected(std::array<std::shared_ptr<ToolSelector>, SIZE>& selectors)
{
	int selected = -1;
	for (size_t i = 0; i < selectors.size(); i++)
	{
		if (selectors[i]->getSelected())
			selected = i;
	}
	return selected;
}
