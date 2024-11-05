#include "pch.h"
#include "LobbyUIState.h"
#include "Client.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Settings.h"
#include "Graphics.h"

// Helper classes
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


// LobbyUIState implementation
void LobbyUIState::syncFlipThroughSetting(FlipThroughTypes type, int newSetting)
{
	m_currentFlipThroughSetOption[type] = newSetting;
	for (size_t i = 0; i < DropDownOptionsMax; i++)
	{
		if (m_options[type][i] == newSetting)
		{
			//Figure out how many times we need to flip right
			int steps = int(i) - m_flipThroughOptions[type]->vectorIndex;
			if (steps > 0)
			{
				for (size_t iSteps = 0; iSteps < steps; iSteps++)
				{
					m_flipThroughOptions[type]->flipRight();
				}
			}
			if (steps < 0)
			{
				for (size_t iSteps = 0; iSteps < abs(steps); iSteps++)
				{
					m_flipThroughOptions[type]->flipLeft();
				}
			}
		}
	}
}

bool LobbyUIState::isNumber(const std::wstring& str)
{
	bool isNumber = true;

	isNumber = !str.empty();

	if (isNumber)
	{
		for (size_t i = 0; i < str.size(); i++)
		{
			isNumber = std::isdigit(str.at(i));

			if (!isNumber)
			{
				break;
			}
		}
	}

	return isNumber;
}

void LobbyUIState::setColorSelectionSectionPosition(ClientID clientId)
{
	if (clientId == CLIENT_ID_NULL)
		return;

	float itemHeight = 25;
	float itemStep = 25;
	if (Client::getInstance()->m_teams) {
		for (size_t iTeam = 0; iTeam < ARRAYSIZE(m_teamPlayers); iTeam++)
		{
			for (size_t iPlayer = 0; iPlayer < m_teamPlayers[iTeam].size(); iPlayer++)
			{
				if (m_teamPlayers[iTeam][iPlayer].readySet.playerId == clientId) {
					D2D1_POINT_2F globalPos = m_teamPlayers[iTeam][iPlayer].m_color->getParent()->getHierarchyMatrix().TransformPoint(D2D1::Point2F(0, 0));
					m_colorSelectionSection->setTranslation(float2(globalPos.x, globalPos.y) + float2(m_teamListSectionSize.x + 20, 0));
				}
			}
		}
	}
	else {
		for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
		{
			if (m_playerNames[i].readySet.playerId == clientId) {
				D2D1_POINT_2F globalPos = m_playerNames[i].m_color->getParent()->getHierarchyMatrix().TransformPoint(D2D1::Point2F(0, 0));
				m_colorSelectionSection->setTranslation(float2(globalPos.x, globalPos.y) + float2(m_playerListSectionSize.x + 20, 0));

				break;
			}
		}
	}
}

void LobbyUIState::updatePlayerBackground(ClientID clientId)
{
	// find index
	const std::vector<ServerToClient::ReadySet>& players = Client::getInstance()->m_readySet;
	int playerListIndex = -1;
	for (size_t i = 0; i < players.size(); i++)
	{
		if (players[i].playerId == clientId) {
			playerListIndex = (int)i;
			break;
		}
	}

	if (playerListIndex == -1) {
		m_playerListSection_playerBackground->setVisibility(false);
	}
	else {
		float itemHeight = 25;
		float itemStep = 25;
		float2 pos = float2(0, 20 + itemHeight / 2);
		pos.y += (float)playerListIndex * (itemHeight + itemStep);
		m_playerListSection_playerBackground->setTranslation(pos);
		m_playerListSection_playerBackground->setVisibility(true);
	}
}

void LobbyUIState::updateLobbyPlayer(LobbyPlayer& lobbyPlayer, const ServerToClient::ReadySet& playerInfo, bool localPlayer)
{
	lobbyPlayer.readySet = playerInfo;
	lobbyPlayer.m_playerName->setText(playerInfo.name);
	lobbyPlayer.m_playerName->setColor(localPlayer ? Color(0xf79617, 1.0f) : Color(0xffffff, 1.0f));
	lobbyPlayer.m_playerReady->setCheckedStatus(playerInfo.readyState);
	lobbyPlayer.m_playerReady->setVisibility(true);
	float3 color = playerInfo.color;
	float darkenFactor = 0.65f;
	unsigned long colorHex = (((int)(color.x * 255) & 0xff) << 16) + (((int)(color.y * 255) & 0xff) << 8) + ((int)(color.z * 255) & 0xff);
	unsigned long hoverHex = (((int)(color.x * 255 * darkenFactor) & 0xff) << 16) + (((int)(color.y * 255 * darkenFactor) & 0xff) << 8) + ((int)(color.z * 255 * darkenFactor) & 0xff);
	if (localPlayer) {
		lobbyPlayer.m_color->setButtonColor(Color(colorHex, 1.0f), Color(hoverHex, 1.0f), Color(colorHex, 1.0f));
		lobbyPlayer.m_color->setButtonOutlineColor(Color(0xffffff, 1.0f), Color(0xf79617, 1.0f), Color(0xffffff, 1.0f));
	}
	else {
		lobbyPlayer.m_color->setButtonColor(Color(colorHex, 1.0f), Color(colorHex, 1.0f), Color(colorHex, 1.0f));
	}
}

void LobbyUIState::resetLobbyPlayer(LobbyPlayer& lobbyPlayer)
{
	lobbyPlayer.readySet = ServerToClient::ReadySet();
	// empty slot
	if (Client::getInstance()->m_teams)
		lobbyPlayer.m_playerName->setText(L"");
	else
		lobbyPlayer.m_playerName->setText(L"----------");
	lobbyPlayer.m_playerName->setColor(Color(0xffffff, 1.0f));
	lobbyPlayer.m_playerReady->setCheckedStatus(false);
	lobbyPlayer.m_playerReady->setVisibility(false);
	lobbyPlayer.m_color->setButtonColor(Color(0xffffff, 0.2f), Color(0xffffff, 1.f), Color(0xffffff, 1.f));
	lobbyPlayer.m_color->setButtonOutlineColor(Color(0xffffff, 0.2f), Color(0xffffff, 1.f), Color(0xffffff, 1.f));
}

void LobbyUIState::updateSetupTab_matchSettings(double dt)
{
	bool optionsChanged = false;

	//Reset button
	if (m_resetOption->checkMouseClick())
	{
		//Set standard settings
		for (size_t i = 0; i < FlipThroughTypesMax; i++)
		{
			m_currentFlipThroughSetOption[i] = m_options[i][2];
			syncFlipThroughSetting(FlipThroughTypes(i), m_currentFlipThroughSetOption[i]);
		}

		m_gameRuleSliders[GameTime]->ruleSlider->setCurrentValue(m_standardGameTime);
		m_gameRuleSliders[PointsToWin]->ruleSlider->setCurrentValue(m_standardPointsToWin);
		m_gameRuleSliders[WormCount]->ruleSlider->setCurrentValue((float)m_standardWormCount);
		m_teamsCheck->setCheckedStatus(false);

		//Stream settings TODO:: ADD POWER UPS AND HOTSPOTS
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetGameTime, int(m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue()));
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetPointsToWin, int(m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetWormCount, int(m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue()));
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetMineralDensity, m_currentFlipThroughSetOption[MineralDensity]);
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetMapSize, float(m_currentFlipThroughSetOption[MapSize]));
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetHotSpotFrequency, m_currentFlipThroughSetOption[HotSpotFreq]);
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetPowerUpFrequency, m_currentFlipThroughSetOption[PowerUpFreq]);
		Client::getInstance()->sendLobbyMessage<bool>(ClientToServer::LobbyMessage::SetTeams, false);

		optionsChanged = true;
	}

	//Seed input
	if (m_seedInput->checkInput((float)dt))
	{

		if (isNumber(m_seedInput->getInput()))
		{
			int input = -1;
			try
			{
				throw stoi(m_seedInput->getInput());
			}
			catch (const std::exception&)
			{
				m_seedInput->setError(L"Invalid number");
			}
			catch (int i)
			{
				input = i;
			}

			if (input > 0 && input <= MAXINT32)
			{
				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetSeed, input);
				optionsChanged = true;
			}
			else
			{
				m_seedInput->setError(L"Invalid number");
			}
		}
		else
		{
			m_seedInput->setError(L"Please enter a number");
		}
	};

	//Game time
	if (m_gameRuleSliders[GameTime]->ruleSlider->checkMouseHold())
	{
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetGameTime, int(m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue()));
		optionsChanged = true;
	}

	//Points to win
	if (m_gameRuleSliders[PointsToWin]->ruleSlider->checkMouseHold())
	{
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetPointsToWin, int(m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));
		optionsChanged = true;
	}

	//Worm Count
	if (m_gameRuleSliders[WormCount]->ruleSlider->checkMouseHold())
	{
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetWormCount, int(m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue()));
		optionsChanged = true;
	}

	// Add Bot Button
	if (m_addBotButton->checkMouseClick()) {
		LobbyPacket message = Client::getInstance()->createLobbyMessage(ClientToServer::LobbyMessage::AddBot);
		Client::getInstance()->sendServerMessage(message);
	}

	//Teams toggle
	if (m_teamsCheck->checkIfMouseChecked())
	{
		Client::getInstance()->m_teams = true;
		Client::getInstance()->sendLobbyMessage<bool>(ClientToServer::LobbyMessage::SetTeams, true);
		optionsChanged = true;
	}
	else if (m_teamsCheck->checkIfMouseUnchecked())
	{
		Client::getInstance()->m_teams = false;
		Client::getInstance()->sendLobbyMessage<bool>(ClientToServer::LobbyMessage::SetTeams, false);
		optionsChanged = true;
	}

	for (size_t i = 0; i < GameRuleSliderTypes::SliderMax; i++)
		m_gameRuleSliders[i]->updateInteraction();

	// Update flip through
	for (size_t i = 0; i < FlipThroughTypesMax; i++)
	{
		if (m_flipThroughOptions[i]->updateInteraction())
		{
			optionsChanged = true;
			m_currentFlipThroughSetOption[i] = m_options[i][m_flipThroughOptions[i]->vectorIndex];

			switch (i)
			{
			case MineralDensity:
				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetMineralDensity, m_currentFlipThroughSetOption[MineralDensity]);
				break;
			case MapSize:
				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetMapSize, float(m_currentFlipThroughSetOption[MapSize]));
				break;
			case HotSpotFreq:
				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetHotSpotFrequency, m_currentFlipThroughSetOption[HotSpotFreq]);
				break;
			case PowerUpFreq:
				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetPowerUpFrequency, m_currentFlipThroughSetOption[PowerUpFreq]);
				break;
			default:
				break;
			}
		}
	}
	if (optionsChanged)
	{
		//Set upper limit for score goal
		//m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(1.f, float(max(float(m_currentFlipThroughSetOption[MineralDensity] * m_currentFlipThroughSetOption[MapSize] / tempNrOfPlayers) * 1.2f, 10.f)));
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::SetPointsToWin, int(m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));

		//Smooths out setting settings
		Client::getInstance()->setLobbySettings(
			(int)m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue(),
			(int)m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue(),
			m_currentFlipThroughSetOption[MineralDensity],
			(float)m_currentFlipThroughSetOption[MapSize],
			Client::getInstance()->m_lobbySettings.seed,
			Client::getInstance()->m_lobbySettings.teams
		);
	}

	m_gameRuleSliders[GameTime]->ruleDescriptor->setText(L"Game time: " + std::to_wstring((UINT)m_gameRuleSliders[GameTime]->ruleSlider->getSliderValue()) + L" min");
	m_gameRuleSliders[PointsToWin]->ruleDescriptor->setText(L"Points to win: " + std::to_wstring((UINT)m_gameRuleSliders[PointsToWin]->ruleSlider->getSliderValue()));
	m_gameRuleSliders[WormCount]->ruleDescriptor->setText(L"Larry Count: " + std::to_wstring((UINT)m_gameRuleSliders[WormCount]->ruleSlider->getSliderValue()));
}

void LobbyUIState::updateSetupTab_loadout(double dt)
{
	PlayerLoadoutInfo& info = Client::getInstance()->getPlayerLoadoutInfo();
	size_t selectionIndex = 0; // Note: reused for all tools
	if (updateToolSelectors(m_toolSelectors_explosion, selectionIndex)) {
		info.m_explosionToolType = (ExplosionToolType)selectionIndex;
	}
	if (updateToolSelectors(m_toolSelectors_melee, selectionIndex)) {
		info.m_meleeToolType = (MeleeToolType)selectionIndex;
	}
	if (updateToolSelectors(m_toolSelectors_movement, selectionIndex)) {
		info.m_movementToolType = (MovementToolType)selectionIndex;
	}
	if (updateToolSelectors(m_toolSelectors_scanner, selectionIndex)) {
		info.m_scannerToolType = (ScannerToolType)selectionIndex;
	}

	if (Controls::usingGamePad())
	{
		int selectedOption = -1;
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_UP))
		{
			m_selectedCategory = max(m_selectedCategory - 1, 0);
			if (m_selectedCategory == 0)
			{
				m_explosionRect->setVisibility(true);
				m_meleeRect->setVisibility(false);
				m_movementRect->setVisibility(false);
				m_scannerRect->setVisibility(false);
			}
			if (m_selectedCategory == 1)
			{
				m_explosionRect->setVisibility(false);
				m_meleeRect->setVisibility(true);
				m_movementRect->setVisibility(false);
				m_scannerRect->setVisibility(false);
			}
			if (m_selectedCategory == 2)
			{
				m_explosionRect->setVisibility(false);
				m_meleeRect->setVisibility(false);
				m_movementRect->setVisibility(true);
				m_scannerRect->setVisibility(false);
			}
			if (m_selectedCategory == 3)
			{
				m_explosionRect->setVisibility(false);
				m_meleeRect->setVisibility(false);
				m_movementRect->setVisibility(false);
				m_scannerRect->setVisibility(true);
			}
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_DOWN))
		{
			m_selectedCategory = min(m_selectedCategory + 1, 3);
			if (m_selectedCategory == 0)
			{
				m_explosionRect->setVisibility(true);
				m_meleeRect->setVisibility(false);
				m_movementRect->setVisibility(false);
				m_scannerRect->setVisibility(false);
			}
			if (m_selectedCategory == 1)
			{
				m_explosionRect->setVisibility(false);
				m_meleeRect->setVisibility(true);
				m_movementRect->setVisibility(false);
				m_scannerRect->setVisibility(false);
			}
			if (m_selectedCategory == 2)
			{
				m_explosionRect->setVisibility(false);
				m_meleeRect->setVisibility(false);
				m_movementRect->setVisibility(true);
				m_scannerRect->setVisibility(false);
			}
			if (m_selectedCategory == 3)
			{
				m_explosionRect->setVisibility(false);
				m_meleeRect->setVisibility(false);
				m_movementRect->setVisibility(false);
				m_scannerRect->setVisibility(true);
			}
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_RIGHT))
		{
			if (m_selectedCategory == 0)
			{
				selectedOption = min(getSelected(m_toolSelectors_explosion) + 1, (int)ExplosionToolType::LENGTH - 1);
				selectInSelectors(m_toolSelectors_explosion, selectedOption);
				info.m_explosionToolType = (ExplosionToolType)selectedOption;
			}
			if (m_selectedCategory == 1)
			{
				selectedOption = min(getSelected(m_toolSelectors_melee) + 1, (int)MeleeToolType::LENGTH - 1);
				selectInSelectors(m_toolSelectors_melee, selectedOption);
				info.m_meleeToolType = (MeleeToolType)selectedOption;
			}
			if (m_selectedCategory == 2)
			{
				selectedOption = min(getSelected(m_toolSelectors_movement) + 1, (int)MovementToolType::LENGTH - 1);
				selectInSelectors(m_toolSelectors_movement, selectedOption);
				info.m_movementToolType = (MovementToolType)selectedOption;
			}
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_LEFT))
		{
			if (m_selectedCategory == 0)
			{
				selectedOption = max(getSelected(m_toolSelectors_explosion) - 1, 0);
				selectInSelectors(m_toolSelectors_explosion, selectedOption);
				info.m_explosionToolType = (ExplosionToolType)selectedOption;
			}
			if (m_selectedCategory == 1)
			{
				selectedOption = max(getSelected(m_toolSelectors_melee) - 1, 0);
				selectInSelectors(m_toolSelectors_melee, selectedOption);
				info.m_meleeToolType = (MeleeToolType)selectedOption;
			}
			if (m_selectedCategory == 2)
			{
				selectedOption = max(getSelected(m_toolSelectors_movement) - 1, 0);
				selectInSelectors(m_toolSelectors_movement, selectedOption);
				info.m_movementToolType = (MovementToolType)selectedOption;
			}
		}
	}
	else
	{
		m_explosionRect->setVisibility(false);
		m_meleeRect->setVisibility(false);
		m_movementRect->setVisibility(false);
		m_scannerRect->setVisibility(false);
	}
}

LobbyUIState::LobbyUIState() : StateItem("LobbyUIState")
{
	// Create the most common formats we will use
	m_buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
	m_generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	m_generalLargeTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_listTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	m_optionsTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
	m_rulesTextFormat = std::make_shared<TextFormat>(L"Blogger Sans", 18.0f);
	m_sliderFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 10.0f);
	m_titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	m_generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_generalLargeTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_listTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_listTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_optionsTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_rulesTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_countDownSound.setSound("lobbyCountdown");
	m_countDownEndSound.setSound("lobbyCountdownEnd");

	// Create button
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), m_buttonFormat, L"BACK", 10.0f);
	m_lobbyName = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::TOP), m_titleTextFormat, L"LOBBY " + std::to_wstring(Client::getInstance()->m_lobbyId));

	std::shared_ptr<TextFormat> colorTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> colorButtonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	colorTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_loadingText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y13, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), m_titleTextFormat, L"Loading ...");
	m_loadingImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");

	m_blackImage = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Black.png");

	// - - Options - -

	//Flip through options

	m_dropDownTypeOptions[MineralDensity][0] = L"None";
	m_dropDownTypeOptions[MineralDensity][1] = L"Low";
	m_dropDownTypeOptions[MineralDensity][2] = L"Medium";
	m_dropDownTypeOptions[MineralDensity][3] = L"High";
	m_dropDownTypeOptions[MineralDensity][4] = L"Too high";

	m_dropDownTypeOptions[MapSize][0] = L"Tiny";
	m_dropDownTypeOptions[MapSize][1] = L"Small";
	m_dropDownTypeOptions[MapSize][2] = L"Medium";
	m_dropDownTypeOptions[MapSize][3] = L"Large";
	m_dropDownTypeOptions[MapSize][4] = L"Too big";

	m_dropDownTypeOptions[HotSpotFreq][0] = L"None";
	m_dropDownTypeOptions[HotSpotFreq][1] = L"Low";
	m_dropDownTypeOptions[HotSpotFreq][2] = L"Medium";
	m_dropDownTypeOptions[HotSpotFreq][3] = L"High";
	m_dropDownTypeOptions[HotSpotFreq][4] = L"Too high";

	m_dropDownTypeOptions[PowerUpFreq][0] = L"None";
	m_dropDownTypeOptions[PowerUpFreq][1] = L"Low";
	m_dropDownTypeOptions[PowerUpFreq][2] = L"Medium";
	m_dropDownTypeOptions[PowerUpFreq][3] = L"High";
	m_dropDownTypeOptions[PowerUpFreq][4] = L"Too high";

	// player list section
	float2 screenSize((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	{
		float headerHeight = 50.f;
		float itemHeight = 25;
		float itemStep = 25;
		m_playerListSectionPosition = float2(screenSize.x / 2, 200 + headerHeight);
		m_playerListSectionSize = float2(400, 20 + MAX_PLAYER_COUNT * itemHeight + (MAX_PLAYER_COUNT - 1) * itemStep + 20);
		{ // main section
			float2 pos = m_playerListSectionPosition;
			m_playerListSection = std::make_shared<WindowPanel>(GridPosition(float2(), m_playerListSectionSize, HorAlign::Center, VerAlign::Top), L"Players", headerHeight);
			m_playerListSection->setIsRootParent();
			m_playerListSection->setTranslation(pos);
		}
		{ // players
			{ // local client player background
				std::shared_ptr<UIGroup> playerBackground = std::make_shared<UIGroup>();
				m_playerListSection->addChild(playerBackground);
				m_playerListSection_playerBackground = playerBackground;

				float2 size(m_playerListSectionSize.x, itemHeight * 2);
				float2 pos(0, 0);
				std::shared_ptr<PlainSquare> back1 = std::make_shared<PlainSquare>(GridPosition(pos, size));
				back1->setColor(Color(0xffffff, 0.2f));
				playerBackground->addChild(back1);
				std::shared_ptr<PlainSquare> back2 = std::make_shared<PlainSquare>(GridPosition(pos, size * float2(1.f, 0.8f)));
				back2->setColor(Color(0xffffff, 0.1f));
				playerBackground->addChild(back2);

				updatePlayerBackground(-1);
			}
			for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
			{
				{ // checkbox
					float2 size(itemHeight, itemHeight);
					float2 pos = float2(20 + size.x / 2, 0);
					m_playerNames[i].m_playerReady = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), m_generalTextFormat, L"");
				}
				{ // name
					float2 size(300, itemHeight);
					float2 pos = float2(20 + itemHeight + 20 + size.x / 2, 0);
					m_playerNames[i].m_playerName = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), m_generalTextFormat, L"");
				}
				{ // color
					float2 size(itemHeight, itemHeight);
					float2 pos = float2(m_playerListSectionSize.x - size.x / 2 - 20, 0);
					std::shared_ptr<Button> newEntryColorLeft = std::make_unique<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), m_buttonFormat, L"");
					newEntryColorLeft->setButtonColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
					newEntryColorLeft->setButtonOutlineColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
					newEntryColorLeft->setButtonOutlineThickness(2.5f);
					m_playerNames[i].m_color = newEntryColorLeft;
				}
				std::shared_ptr<UIGroup> playerGroup = std::make_shared<UIGroup>();
				playerGroup->setTranslation(-m_playerListSectionSize.x / 2, 20 + itemHeight / 2 + i * (itemHeight + itemStep));
				playerGroup->addChild(m_playerNames[i].m_playerReady);
				playerGroup->addChild(m_playerNames[i].m_playerName);
				playerGroup->addChild(m_playerNames[i].m_color);
				m_playerListSection->addChild(playerGroup);
			}
		}
		{ // countdown
			m_countDown = std::make_shared<Text>(GridPosition(float2(0, m_playerListSectionSize.y + 75), float2(100.0f, 50.0f)), m_titleTextFormat, L"");
			m_playerListSection->addChild(m_countDown);
		}
	}

	// player name input
	{
		float2 pos(screenSize.x / 2, screenSize.y - 50);
		float2 size(300, 60);
		m_nameInput = std::make_unique<Input>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Bottom), L"Player Name");
		m_nameInput->setTranslation(pos);
		m_nameInput->setIsRootParent();
	}

	// color selection
	{
		int colorCount = 8;
		int colorItemRowCount = 4;
		int colorItemColCount = colorCount / colorItemRowCount;
		float2 colorItemSize(40, 30);
		float2 colorItemStep(20, 20);
		float2 colorSectionPadding(20, 20);
		float2 colorSectionSize(colorItemRowCount * colorItemSize.x + (colorItemRowCount - 1) * colorItemStep.x + colorSectionPadding.x * 2, colorItemColCount * colorItemSize.y + (colorItemColCount - 1) * colorItemStep.y + colorSectionPadding.y * 2);
		{ // background
			float2 size = colorSectionSize;
			m_colorSelectionSection = std::make_unique<PlainSquare>(GridPosition(float2(), size, HorAlign::Left, VerAlign::Center));
			m_colorSelectionSection->setRoundness(5.0f);
			m_colorSelectionSection->setOpacity(0.5f);
			m_colorSelectionSection->setOutlineRender(true);
			m_colorSelectionSection->setColor(0x000000);
			m_colorSelectionSection->setOutlineColor(0xffffff);
		}
		{ // colors
			float2 size = colorItemSize;
			float2 colorItemBasePos = float2(0, -colorSectionSize.y / 2) + colorSectionPadding + size / 2;
			for (int i = 0; i < colorCount; i++)
			{
				int x = i % colorItemRowCount;
				int y = i / colorItemRowCount;
				float2 pos = colorItemBasePos + float2(x * (colorItemSize.x + colorItemStep.x), y * (colorItemSize.y + colorItemStep.y));
				std::shared_ptr<Button> button = std::make_shared<Button>(GridPosition(pos, size), colorButtonFormat, L"", 10.0f);
				m_colorOptions.push_back(button);
				m_colorSelectionSection->addChild(button);
			}
		}
	}

	{ // ready button
		float2 size(150, 50);
		float2 pos = screenSize / 2 + float2(0, 300);
		m_readyButton = std::make_shared<Button>(GridPosition(float2(), size, HorAlign::Center, VerAlign::Top), m_buttonFormat, L"READY", 10.0f);
		m_readyButton->setIsRootParent();
		m_readyButton->setTranslation(pos);
		m_readyButton->setButtonColor(UIPalette::Purple, UIPalette::Purple, UIPalette::Purple);
		m_readyButton->setButtonOutlineColor(UIPalette::Transparent, UIPalette::White, UIPalette::CarrotOrange);
		m_readyButton->setButtonOutlineThickness(2.5f);
		m_readyButtonSymbol = std::make_shared<SVGLoader>(GridPosition(pos - float2(110, 0), size * 0.9f, HorAlign::Center, VerAlign::Top), L"Xbox_A.svg");
	}

	// Team Sections
	{
		float itemHeight = 25;
		float itemStep = 30;
		float padding = 25;
		int teamCount = MAX_TEAM_COUNT;
		int teamSize = MAX_TEAM_SIZE;

		int teamColumnCount = 2;
		int teamRowCount = teamCount / teamColumnCount;

		float2 sectionSize(400, padding * 2 + teamSize * itemHeight + (teamSize - 1) * itemStep);
		float2 panelSize = sectionSize + float2(0, 50); // includes header size
		m_teamListSectionSize = sectionSize;
		float2 totalSectionsSize(teamColumnCount * panelSize.x + (teamColumnCount - 1) * padding, teamRowCount * panelSize.y + (teamRowCount - 1) * padding);
		for (size_t iTeam = 0; iTeam < ARRAYSIZE(m_teamSections); iTeam++)
		{
			std::shared_ptr<WindowPanel>& section = m_teamSections[iTeam];
			m_teamPlayers[iTeam].resize(teamCount);
			std::vector<LobbyPlayer>& players = m_teamPlayers[iTeam];
			std::wstring teamName = std::wstring(m_teamColors.m_teamNames[iTeam].begin(), m_teamColors.m_teamNames[iTeam].end());
			section = std::make_shared<WindowPanel>(GridPosition(float2(), sectionSize), teamName);
			section->setIsRootParent();
			int teamSectionX = (int)iTeam % teamColumnCount;
			int teamSectionY = (int)iTeam / teamColumnCount;
			section->setTranslation(screenSize / 2 - totalSectionsSize / 2 + float2(teamSectionX * (panelSize.x + padding), teamSectionY * (panelSize.y + padding)) + sectionSize / 2);
			section->setHeaderGradient(Color(m_teamColors.m_colorList[iTeam], 1.f), Color(m_teamColors.m_colorList[iTeam] * 0.4f, 1.f));
			section->getBodyRectangle()->getFillBrush().setSolidColor(UIPalette::Black);
			for (size_t iPlayer = 0; iPlayer < teamSize; iPlayer++)
			{
				LobbyPlayer& player = players[iPlayer];
				std::shared_ptr<UIGroup> playerGroup = std::make_shared<UIGroup>();
				playerGroup->setTranslation(-sectionSize / 2 + float2(0, padding + itemHeight / 2 + (int)iPlayer * (itemHeight + itemStep)));
				section->addChild(playerGroup);
				{ // background
					float2 pos(sectionSize.x / 2, 5);
					float2 size(sectionSize.x - 20, itemHeight + itemStep / 2);
					std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(GridPosition(pos, size));
					background->setSolidFillColor(0x1F1221);
					background->setRoundness(itemHeight / 2);
					playerGroup->addChild(background);
				}
				{ // background
					float2 pos(sectionSize.x / 2, 0);
					float2 size(sectionSize.x - 20, itemHeight + itemStep / 2);
					std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(GridPosition(pos, size));
					background->setSolidFillColor(UIPalette::DarkPurple);
					background->setRoundness(itemHeight / 2);
					playerGroup->addChild(background);
				}
				{ // Checkbox
					float2 size(itemHeight, itemHeight);
					float2 pos(20 + size.x / 2, 0);
					player.m_playerReady = std::make_shared<Checkbox>(GridPosition(pos, size), m_generalTextFormat, L"", 0.f);
					playerGroup->addChild(player.m_playerReady);
				}
				{ // Name
					float2 size(300, itemHeight);
					float2 pos(20 + itemHeight + 20, 0);
					player.m_playerName = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"");
					playerGroup->addChild(player.m_playerName);
				}
				{ // Color
					float2 size(itemHeight, itemHeight);
					float2 pos(sectionSize.x - 20 - size.x / 2, 0);
					player.m_color = std::make_shared<Button>(GridPosition(pos, size), m_generalTextFormat, L"");
					player.m_color->setVisibility(false); // when in teams this is not neccessary to show.
					playerGroup->addChild(player.m_color);
				}
			}
		}
		{ // Switch Team Buttons
			std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
			textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
			textFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
			for (size_t i = 0; i < ARRAYSIZE(m_switchTeamButtons); i++)
			{
				float2 pos(sectionSize.x / 2, 0);
				float2 size(sectionSize.x - 20, itemHeight + itemStep / 2);
				m_switchTeamButtons[i] = std::make_shared<Button>(GridPosition(pos, size), textFormat, L"+", 0.f, itemHeight / 2);
				m_switchTeamButtons[i]->setButtonColor(UIPalette::Transparent, UIPalette::Purple, UIPalette::Purple);
				m_switchTeamButtons[i]->setButtonOutlineThickness(0.f);
				m_switchTeamButtons[i]->setVisibility(false);
			}
		}
	}

	// Player Queue Section
	{
		float padding = 20;
		int nrOfItems = 5;
		float itemHeight = 25;
		float itemStep = 25;
		float headerSize = 50.f;
		float2 playerQueueSectionSize(400, padding * 2 + nrOfItems * itemHeight + (nrOfItems - 1) * itemStep);
		{ // Main Section Group
			float2 pos(screenSize.x - playerQueueSectionSize.x / 2 - 50, playerQueueSectionSize.y / 2 + 50 + headerSize);
			m_playerQueueSection = std::make_shared<WindowPanel>(GridPosition(float2(), playerQueueSectionSize), L"Queued Players", headerSize);
			m_playerQueueSection->setTranslation(pos);
			m_playerQueueSection->setIsRootParent();
		}
		{ // items
			float2 itemSize(300, itemHeight);
			float2 basePos(0, -playerQueueSectionSize.y / 2 + padding + itemSize.y / 2);

			m_playerQueue_scrollableList = std::make_shared<ScrollableList>();
			m_playerQueue_scrollableList->setGridPosition(GridPosition(
				float2(),
				float2(playerQueueSectionSize.x, playerQueueSectionSize.y),
				HorAlign::Center, VerAlign::Top));
			m_playerQueue_scrollableList->setTranslation(0, -playerQueueSectionSize.y / 2);
			m_playerQueue_scrollableList->setListSelectable(false);
			m_playerQueue_scrollableList->setItemPadding(25);
			m_playerQueue_scrollableList->setEdgePadding(0, 0, 25, 25);
			m_playerQueueSection->addChild(m_playerQueue_scrollableList);
		}
	}

	// Setup Tab Section
	{
		m_setupTabSectionSize = float2(400, screenSize.y);
		float2 sectionSize = m_setupTabSectionSize;
		{ // Main Section Group
			float2 pos(-sectionSize.x, 0);
			m_setupTabSection = std::make_shared<UIGroup>();
			m_setupTabSection->setTranslation(pos);
			m_setupTabSection->setIsRootParent();
		}
		{ // background
			float2 size = sectionSize;
			float2 pos(0, 0);
			std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
			m_setupTabSection->addChild(shape);
			shape->setRoundness(5.0f);
			shape->setOutlineRender(false);
			shape->setColor(UIPalette::BlackPurple);
			shape->setOpacity(0.5f);
		}
		{ // tab button
			float2 size(160, 30 + 20);
			float2 pos(sectionSize.x, 105);
			std::shared_ptr<Button> shape = std::make_shared<Button>(GridPosition(float2(), size, HorAlign::Left, VerAlign::Center), m_buttonFormat, L"Settings");
			shape->setTranslation(pos);
			shape->setButtonColor(UIPalette::Purple, UIPalette::Purple, UIPalette::Purple);
			shape->setButtonOutlineColor(UIPalette::White, UIPalette::White, UIPalette::CarrotOrange);
			shape->setButtonOutlineThickness(2.5f);
			m_setupTabSection->addChild(shape);
			m_setupTabButton = shape;
		}
		{ // tab button (loadout)
			float2 size(160, 30 + 20);
			float2 pos(sectionSize.x, 105.f + size.y + 20.f);
			std::shared_ptr<Button> shape = std::make_shared<Button>(GridPosition(float2(), size, HorAlign::Left, VerAlign::Center), m_buttonFormat, L"Loadout");
			shape->setTranslation(pos);
			shape->setButtonColor(UIPalette::Purple, UIPalette::Purple, UIPalette::Purple);
			shape->setButtonOutlineColor(UIPalette::White, UIPalette::White, UIPalette::CarrotOrange);
			shape->setButtonOutlineThickness(2.5f);
			m_setupTabSection->addChild(shape);
			m_loadoutTabButton = shape;
		}
		{ // background edge
			float2 size(10, sectionSize.y + 10);
			float2 pos(sectionSize.x, 0);
			std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top));
			m_setupTabSection->addChild(shape);
			shape->setRoundness(0.0f);
			shape->setOpacity(1.0f);
			shape->setOutlineRender(true);
			shape->setColor(UIPalette::DarkPurple);
			shape->setOutlineColor(0xffffff);
			shape->setOutlineSize(2.5f);
		}
		{ // setup tab content
			m_setupTabContent = std::make_shared<UIGroup>();
			m_setupTabContent->setTranslation(sectionSize / 2);
			m_setupTabSection->addChild(m_setupTabContent);
			{ // add bot button
				float2 size(160, 50);
				float2 pos = float2(0, -300);
				m_addBotButton = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), m_buttonFormat, L"Add Bot");
				m_setupTabContent->addChild(m_addBotButton);
			}
			{ // teams checkbox
				float textOffset = 110;
				float2 size(30, 30);
				float2 pos = float2(-size.x + (textOffset + size.x) / 2, -300 + size.y / 2 + 50);
				m_teamsCheck = std::make_shared<Checkbox>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), colorTextFormat, L"Teams:", textOffset);
				m_setupTabContent->addChild(m_teamsCheck);
			}
			{ // Game Sliders
				uint8_t sliderHeight = 22;
				uint8_t spacing = 75;
				int settingsAlignmentX = 6;
				for (size_t i = 0; i < GameRuleSliderTypes::SliderMax; i++)
				{
					m_gameRuleSliders[i] = std::make_shared<GameRuleSlider>();
					m_gameRuleSliders[i]->setTranslation(float2(0, -100 + spacing * (float)i));
					m_setupTabContent->addChild(m_gameRuleSliders[i]);
				}

				GameRuleSliderInfo slider_gameTime;
				slider_gameTime.sliderBoundaries = float2(1.f, 60.f);
				slider_gameTime.defaultValue = m_standardGameTime;
				slider_gameTime.title = L"Game time";
				slider_gameTime.description = L"Time limit of the match, in minutes";
				m_gameRuleSliders[GameTime]->set(slider_gameTime);

				GameRuleSliderInfo slider_pointsToWin;
				slider_pointsToWin.sliderBoundaries = float2(1.0f, 500.f);
				slider_pointsToWin.defaultValue = m_standardPointsToWin;
				slider_pointsToWin.title = L"Points goal";
				slider_pointsToWin.description = L"Number of banked minerals required to win";
				m_gameRuleSliders[PointsToWin]->set(slider_pointsToWin);

				GameRuleSliderInfo slider_WormCount;
				slider_WormCount.sliderBoundaries = float2(0.f, 5.f);
				slider_WormCount.defaultValue = (float)m_standardWormCount;
				slider_WormCount.title = L"Larry Count";
				slider_WormCount.description = L"Number of Larrys that spawn for each player";
				m_gameRuleSliders[WormCount]->set(slider_WormCount);
			}
			{ // flipThroughOptions
				uint8_t spacing = 75;

				m_flipThroughOptions[FlipThroughTypes::MineralDensity] = std::make_shared<FlipThroughOptions>(L"Amount of minerals placed on the map. Scales with number of players & map size", 185, 90);
				m_flipThroughOptions[FlipThroughTypes::MapSize] = std::make_shared<FlipThroughOptions>(L"Size of map. Scales with number of players", 185, 50);
				m_flipThroughOptions[FlipThroughTypes::HotSpotFreq] = std::make_shared<FlipThroughOptions>(L"Spawn rate of mineral hot spots", 185, 50);
				m_flipThroughOptions[FlipThroughTypes::PowerUpFreq] = std::make_shared<FlipThroughOptions>(L"Spawn rate of power ups", 185, 25);

				for (size_t i = 0; i < FlipThroughTypes::FlipThroughTypesMax; i++)
				{
					if (i != FlipThroughTypes::PowerUpFreq)
						m_setupTabContent->addChild(m_flipThroughOptions[i]);
					m_flipThroughOptions[i]->setTranslation(float2(0, 170 + spacing * (float)i));
					//m_flipThroughOptions[i].move(settingsAlignmentX, sliderHeight - (spacing * (int(SliderMax) + int(i))));
					for (size_t j = 0; j < DropDownOptionsMax; j++)
					{
						m_flipThroughOptions[i]->optionStrings.push_back(m_dropDownTypeOptions[i][j]);
					}
					m_flipThroughOptions[i]->flipLeft();
					m_flipThroughOptions[i]->flipRight();
				}

				m_flipThroughOptions[MineralDensity]->optionTitle->setText(L"Minerals");
				m_flipThroughOptions[MapSize]->optionTitle->setText(L"Map size");
				m_flipThroughOptions[HotSpotFreq]->optionTitle->setText(L"Hot spots");
				m_flipThroughOptions[PowerUpFreq]->optionTitle->setText(L"Power ups");
			}
			{ // Seed
				{ // option
					float2 size(300, 50);
					float2 pos(0, -sectionSize.y / 2 + 50);
					m_seedOption = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top), m_buttonFormat, L"Seed: :)");
					m_setupTabContent->addChild(m_seedOption);
				}
				{ // input
					float2 size(150, 30);
					float2 pos(0, -sectionSize.y / 2 + 50 + 50);
					m_seedInput = std::make_shared<Input>(GridPosition(pos, size, HorAlign::Center, VerAlign::Top), L"Seed input", 0.75f);
					m_setupTabContent->addChild(m_seedInput);
					m_seedInput->setRenderLabel(false);
				}
			}
			{ // reset button
				float2 size(150, 50);
				float2 pos(0, sectionSize.y / 2 - 20);
				m_resetOption = std::make_shared<Button>(GridPosition(pos, size, HorAlign::Center, VerAlign::Bottom), m_buttonFormat, L"Reset");
				m_setupTabContent->addChild(m_resetOption);
			}
		}

		{ // loadout tab content
			std::shared_ptr<UIGroup> loadoutTab_content = std::make_shared<UIGroup>();
			loadoutTab_content->setTranslation(sectionSize.x / 2, 0);
			m_loadoutTabContent = loadoutTab_content;
			m_setupTabSection->addChild(loadoutTab_content);
			{ // Title
				float2 size(200, 50);
				float2 pos = float2(0, 25 + 50 / 2);
				std::shared_ptr<Text> text = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center), m_titleTextFormat, L"Loadout");
				loadoutTab_content->addChild(text);
			}
			{ // Title Underline
				float2 size(sectionSize.x - 50.f, 5.f);
				float2 pos = float2(0, 25 + 50 + 5);
				std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size, HorAlign::Center, VerAlign::Center));
				loadoutTab_content->addChild(shape);
				shape->setColor(Color(float3::One, 1.f));
			}
			{ // Loadout tools
				{ // Explosion Tool
					std::shared_ptr<UIGroup> toolGroup = std::make_shared<UIGroup>();
					toolGroup->setTranslation(-sectionSize.x / 2 + 25.f, 120);
					loadoutTab_content->addChild(toolGroup);
					{ // Title
						float2 size(270, 30);
						float2 pos = float2(0, 0);
						std::shared_ptr<Text> text = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), m_generalLargeTextFormat, L"Explosion Tool");
						toolGroup->addChild(text);
						m_explosionRect = std::make_shared<PlainSquare>(GridPosition(float2(-8, -10), float2(340, 135), HorAlign::Left, VerAlign::Top));
						m_explosionRect->setOutlineRender(true);
						m_explosionRect->setOpacity(0.f);
						m_explosionRect->setRoundness(4.f);
						m_explosionRect->setSkew(float2(-5.f, 0));
						toolGroup->addChild(m_explosionRect);
					}
					// Tools
					auto& selectors = m_toolSelectors_explosion;
					std::wstring toolNames[(UINT8)ExplosionToolType::LENGTH] = {
						L"Dynamite", L"Detonable", L"Rocket", L"Magnetic Bomb"
					};

					// Parameters
					const float containerWidth = 320; // Width of the area where buttons are placed
					const float spacing = 10; // Space between buttons
					const float buttonHeight = 75; // Height of a button
					const float verticalOffset = 30 + 10; // Vertical offset from the top

					const float totalSpacing = (selectors.size() - 1) * spacing;
					const float availableWidth = containerWidth - totalSpacing;

					const float buttonWidth = availableWidth / selectors.size(); // Width of a button

					for (size_t i = 0; i < selectors.size(); i++)
					{
						float2 pos((buttonWidth + spacing) * (float)i, verticalOffset);	// todo
						float2 size(buttonWidth, buttonHeight);
						std::shared_ptr<ToolSelector> toolShape = std::make_shared<ToolSelector>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), toolNames[i]);
						selectors[i] = toolShape;
						toolGroup->addChild(toolShape);
					}
				}
				{ // Melee Tool
					std::shared_ptr<UIGroup> toolGroup = std::make_shared<UIGroup>();
					toolGroup->setTranslation(-sectionSize.x / 2 + 25.f, 120 + (115 + 30) * 1);
					loadoutTab_content->addChild(toolGroup);
					{ // Title
						float2 size(270, 30);
						float2 pos = float2(0, 0);
						std::shared_ptr<Text> text = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), m_generalLargeTextFormat, L"Melee Tool");
						toolGroup->addChild(text);
						m_meleeRect = std::make_shared<PlainSquare>(GridPosition(float2(-8, -10), float2(340, 135), HorAlign::Left, VerAlign::Top));
						m_meleeRect->setOutlineRender(true);
						m_meleeRect->setOpacity(0.f);
						m_meleeRect->setRoundness(4.f);
						m_meleeRect->setVisibility(false);
						m_meleeRect->setSkew(float2(-5.f, 0));
						toolGroup->addChild(m_meleeRect);
					}
					// Tools
					auto& selectors = m_toolSelectors_melee;
					std::wstring toolNames[(UINT8)MeleeToolType::LENGTH] = {
						L"Pickaxe", L"Shovel", L"Drill"
					};
					for (size_t i = 0; i < selectors.size(); i++)
					{
						float2 pos(110 * (float)i, 30 + 10);
						float2 size(100, 75);
						std::shared_ptr<ToolSelector> toolShape = std::make_shared<ToolSelector>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), toolNames[i]);
						selectors[i] = toolShape;
						toolGroup->addChild(toolShape);
					}
				}
				{ // Movement Tool
					std::shared_ptr<UIGroup> toolGroup = std::make_shared<UIGroup>();
					toolGroup->setTranslation(-sectionSize.x / 2 + 25.f, 120 + (115 + 30) * 2);
					loadoutTab_content->addChild(toolGroup);
					{ // Title
						float2 size(270, 30);
						float2 pos = float2(0, 0);
						std::shared_ptr<Text> text = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), m_generalLargeTextFormat, L"Movement Tool");
						toolGroup->addChild(text);
						m_movementRect = std::make_shared<PlainSquare>(GridPosition(float2(-8, -10), float2(340, 135), HorAlign::Left, VerAlign::Top));
						m_movementRect->setOutlineRender(true);
						m_movementRect->setOpacity(0.f);
						m_movementRect->setRoundness(4.f);
						m_movementRect->setVisibility(false);
						m_movementRect->setSkew(float2(-5.f, 0));
						toolGroup->addChild(m_movementRect);
					}
					// Tools
					auto& selectors = m_toolSelectors_movement;
					std::wstring toolNames[(UINT8)MovementToolType::LENGTH] = {
						L"Grapple", L"Jetpack", L"RocketJump"
					};
					for (size_t i = 0; i < selectors.size(); i++)
					{
						float2 pos(110 * (float)i, 30 + 10);
						float2 size(100, 75);
						std::shared_ptr<ToolSelector> toolShape = std::make_shared<ToolSelector>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), toolNames[i]);
						selectors[i] = toolShape;
						toolGroup->addChild(toolShape);
					}
				}
				{ // Scanner Tool
					std::shared_ptr<UIGroup> toolGroup = std::make_shared<UIGroup>();
					toolGroup->setTranslation(-sectionSize.x / 2 + 25.f, 120 + (115 + 30) * 3);
					loadoutTab_content->addChild(toolGroup);
					{ // Title
						float2 size(270, 30);
						float2 pos = float2(0, 0);
						std::shared_ptr<Text> text = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), m_generalLargeTextFormat, L"Scanner Tool");
						toolGroup->addChild(text);
						m_scannerRect = std::make_shared<PlainSquare>(GridPosition(float2(-8, -10), float2(340, 135), HorAlign::Left, VerAlign::Top));
						m_scannerRect->setOutlineRender(true);
						m_scannerRect->setOpacity(0.f);
						m_scannerRect->setRoundness(4.f);
						m_scannerRect->setVisibility(false);
						m_scannerRect->setSkew(float2(-5.f, 0));
						toolGroup->addChild(m_scannerRect);
					}
					// Tools
					auto& selectors = m_toolSelectors_scanner;
					std::wstring toolNames[(UINT8)ScannerToolType::LENGTH] = {
						L"Terrain"
					};
					for (size_t i = 0; i < selectors.size(); i++)
					{
						float2 pos(110 * (float)i, 30 + 10);
						float2 size(100, 75);
						std::shared_ptr<ToolSelector> toolShape = std::make_shared<ToolSelector>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), toolNames[i]);
						selectors[i] = toolShape;
						toolGroup->addChild(toolShape);
					}
				}
			}
		}
	}
}

void LobbyUIState::init()
{

}

void LobbyUIState::update(double dt)
{
	auto pos = m_playerListSectionPosition;
	{
		static double t = 0;
		t += dt;
		pos.x += (float)sin(t) * 100;
	}
	//m_playerListSection->setTranslation(pos);


	CommonMenuFoundation::update(dt);
	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		// Request to leave lobby
		Client::getInstance()->leaveLobby();
		// Game state will change from network request and pop state.
		// Or client will disconnect and pop.
	}

	if (Client::getInstance()->m_gameState == ClientGameState::disconnected ||
		Client::getInstance()->m_gameState == ClientGameState::offline ||
		Client::getInstance()->m_gameState == ClientGameState::lobbyList)
		pop_one(false);

	if (Client::getInstance()->m_gameState == ClientGameState::scoreboard && Client::getInstance()->m_playerStats.size() > 0)
		push<ScoreUIState>();

	//TODO set lobby name
	//TODO get names and ready state, also make additional if necessary
	std::vector<ServerToClient::ReadySet>* playerReadys = &Client::getInstance()->m_readySet;
	// find local player index
	int localPlayerIndex = -1;
	for (size_t i = 0; i < playerReadys->size(); i++)
	{
		if (playerReadys->at(i).playerId == Client::getInstance()->getClientId()) {
			localPlayerIndex = (int)i;
			break;
		}
	}
	// update lobby player
	int teamCounter[MAX_TEAM_COUNT] = { 0, 0, 0, 0 };
	for (size_t i = 0; i < playerReadys->size(); i++)
	{
		const ServerToClient::ReadySet& playerInfo = playerReadys->at(i);
		bool localPlayer = (localPlayerIndex != -1 && localPlayerIndex == i);
		if (!Client::getInstance()->m_teams) {
			// Free for all
			if (i < ARRAYSIZE(m_playerNames)) {
				LobbyPlayer& player = m_playerNames[i];
				updateLobbyPlayer(player, playerInfo, localPlayer);
			}
		}
		else {
			// Teams
			// find team index
			int teamIndex = -1;
			for (size_t i = 0; i < MAX_TEAM_COUNT; i++)
			{
				if (m_teamColors.m_colorList[i] == playerInfo.color) {
					teamIndex = (int)i;
					break;
				}
			}
			// find lobby player
			if (teamIndex != -1) {
				updateLobbyPlayer(m_teamPlayers[teamIndex][teamCounter[teamIndex]], playerInfo, localPlayer);
				teamCounter[teamIndex]++;
			}
		}

		bool isLocalPlayer = (playerInfo.playerId == Client::getInstance()->getClientId());
		if (isLocalPlayer)
			m_readyButton->setText(playerInfo.readyState ? L"UNREADY" : L"READY");
	}
	// Reset empty lobby players
	if (Client::getInstance()->m_teams) {
		for (size_t iTeam = 0; iTeam < MAX_TEAM_COUNT; iTeam++)
		{
			for (size_t iPlayer = teamCounter[iTeam]; iPlayer < m_teamPlayers[iTeam].size(); iPlayer++)
				resetLobbyPlayer(m_teamPlayers[iTeam][iPlayer]);
		}
	}
	else {
		for (size_t i = 0; i < ARRAYSIZE(m_playerNames); i++)
		{
			if (i >= playerReadys->size()) {
				resetLobbyPlayer(m_playerNames[i]);
			}
		}
	}
	// update switch team buttons (only for teams)
	bool isLocalSpectator = (localPlayerIndex == -1);
	if (Client::getInstance()->m_teams) {
		for (size_t iTeam = 0; iTeam < MAX_TEAM_COUNT; iTeam++)
		{
			// update position and visibility
			int firstEmpty = -1;
			bool localPlayerInTeam = false;
			for (size_t iPlayer = 0; iPlayer < m_teamPlayers[iTeam].size(); iPlayer++)
			{
				if (firstEmpty == -1 && m_teamPlayers[iTeam][iPlayer].readySet.playerId == CLIENT_ID_NULL)
					firstEmpty = (int)iPlayer;
				if (m_teamPlayers[iTeam][iPlayer].readySet.playerId == Client::getInstance()->getClientId())
					localPlayerInTeam = true;
			}
			if (firstEmpty != -1 && !localPlayerInTeam) {
				m_switchTeamButtons[iTeam]->setVisibility(true);
				m_teamPlayers[iTeam][firstEmpty].m_playerName->getParent()->addChild(m_switchTeamButtons[iTeam]);
			}
			else {
				m_switchTeamButtons[iTeam]->setVisibility(false);
			}
			// check button press
			if (m_switchTeamButtons[iTeam]->checkMouseClick()) {
				// Switch Color/Team
				Client::getInstance()->changecolor(m_teamColors.m_colorList[iTeam]);
			}
		}
	}
	// update ready button
	if (Client::getInstance()->m_clientType == ClientPlayerType::Player) {
		m_readyButton->setVisibility(true);
		m_readyButtonSymbol->setVisibility(Controls::usingGamePad());
	}
	else {
		m_readyButton->setVisibility(false);
		m_readyButtonSymbol->setVisibility(false);
	}

	// update local player background
	updatePlayerBackground(Client::getInstance()->getClientId());

	// update lobby spectators
	m_playerQueue_scrollableList->updateInteraction();
	const std::vector<ServerToClient::LobbySpectator>& spectators = Client::getInstance()->m_lobbySpectators;
	if (spectators.size() != m_spectatorListItems.size()) {
		m_spectatorListItems.clear();
		m_playerQueue_scrollableList->clearItems();
		m_spectatorListItems.resize(spectators.size());
		for (size_t i = 0; i < m_spectatorListItems.size(); i++)
		{
			m_spectatorListItems[i] = std::make_shared<SpectatorListItem>(GridPosition(float2(), float2(400, 25), HorAlign::Left, VerAlign::Top), m_listTextFormat);
			m_playerQueue_scrollableList->addItem(m_spectatorListItems[i]);
		}
	}
	for (size_t i = 0; i < m_spectatorListItems.size(); i++)
	{
		SpectatorListItem* textElement = m_spectatorListItems[i].get();

		const ServerToClient::LobbySpectator& spectator = spectators[i];
		bool localspectator = (spectators[i].playerId == Client::getInstance()->getClientId());
		textElement->setSelected(localspectator);
		std::wstring str = std::to_wstring(i) + L". " + spectator.name;
		textElement->setText(str);
	}

	// Player uses widget to set their name
	if (m_nameInput->checkInput((float)dt))
	{
		std::string name = wstr2str(m_nameInput->getInput());
		Client::getInstance()->changePlayerName(name);
		Settings::saveAllSettingsJson();
	};

	//Get the options from the server
	NetShared::LobbySettings incomingLobbySettings = Client::getInstance()->m_lobbySettings;

	m_gameRuleSliders[GameTime]->ruleSlider->setCurrentValue((float)incomingLobbySettings.gameTime);
	m_gameRuleSliders[PointsToWin]->ruleSlider->setCurrentValue((float)incomingLobbySettings.pointsGoal);
	m_gameRuleSliders[WormCount]->ruleSlider->setCurrentValue((float)incomingLobbySettings.wormCount);
	m_seedOption->setText(L"Seed: " + std::to_wstring(incomingLobbySettings.seed));
	m_teamsCheck->setCheckedStatus(incomingLobbySettings.teams);
	syncFlipThroughSetting(MineralDensity, incomingLobbySettings.mineralDensity);
	syncFlipThroughSetting(MapSize, int(incomingLobbySettings.mapsize));
	syncFlipThroughSetting(HotSpotFreq, incomingLobbySettings.hotSpotFrequency);
	syncFlipThroughSetting(PowerUpFreq, incomingLobbySettings.powerUpFrequency);

	float tempNrOfPlayers = Clamp(float(incomingLobbySettings.nrOfPlayers), 1.f, 8.f);

	//m_gameRuleSliders[PointsToWin].ruleSlider->setSliderBoundries(1.f, float(max(float(m_currentFlipThroughSetOption[MineralDensity] * m_currentFlipThroughSetOption[MapSize] / tempNrOfPlayers) * 1.2f, 10.f)));
	if (localPlayerIndex != -1) {
		// update color options
		if (!Client::getInstance()->m_teams) {
			if (m_playerNames[localPlayerIndex].m_color->checkMouseClick()) {
				showColorOptions = !showColorOptions;
				if (showColorOptions)
					setColorSelectionSectionPosition(Client::getInstance()->getClientId());
			}
		}
		else {
			for (size_t iTeam = 0; iTeam < MAX_TEAM_COUNT; iTeam++)
			{
				for (size_t iPlayer = 0; iPlayer < m_teamPlayers[iTeam].size(); iPlayer++)
				{
					if (m_teamPlayers[iTeam][iPlayer].readySet.playerId == Client::getInstance()->getClientId()) {
						if (m_teamPlayers[iTeam][iPlayer].m_color->checkMouseClick()) {
							showColorOptions = !showColorOptions;
							if (showColorOptions)
								setColorSelectionSectionPosition(Client::getInstance()->getClientId());
						}
					}
				}
			}
		}
	}

	if (showColorOptions)
	{
		int nrOfOptions;

		if (Client::getInstance()->m_teams)
			nrOfOptions = 4;
		else
			nrOfOptions = (int)m_colorOptions.size();

		for (int i = 0; i < nrOfOptions; i++)
		{
			float3 color = m_teamColors.m_colorList[i];

			float colorMod = 1;

			if (!Client::getInstance()->m_teams)
			{
				std::vector<Enemy> enemies = Client::getInstance()->m_enemies;
				for (int j = 0; j < enemies.size(); j++)
					if (enemies.at(j).color == color || Client::getInstance()->m_playerColor == color)
						colorMod = 0.15f;
			}
			float darkenFactor = 0.65f;
			unsigned long colorHex = (((int)(color.x * 255 * colorMod) & 0xff) << 16) + (((int)(color.y * 255 * colorMod) & 0xff) << 8) + ((int)(color.z * 255 * colorMod) & 0xff);
			unsigned long hoverHex = (((int)(color.x * 255 * darkenFactor * colorMod) & 0xff) << 16) + (((int)(color.y * 255 * darkenFactor * colorMod) & 0xff) << 8) + ((int)(color.z * 255 * darkenFactor * colorMod) & 0xff);
			m_colorOptions.at(i)->setButtonColor(Color(colorHex, 1.0f), Color(hoverHex, 1.0f), Color(colorHex, 1.0f));

			if (m_colorOptions.at(i)->checkMouseClick())
			{
				Client::getInstance()->changecolor(color);
				showColorOptions = !showColorOptions;
			}
			// if team is false, then show all options.
			// if team is true and color option is valid team color, then show option.
			m_colorOptions.at(i)->setVisibility(!Client::getInstance()->m_teams || i < 4);
		}
	}

	if (Client::getInstance()->m_gameState == ClientGameState::countdown || Client::getInstance()->m_gameState == ClientGameState::loadingGame)
	{
	}
	else
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_readyButton->setGamepadDown(true);
		if (m_readyButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_readyButton->setGamepadDown(false);
			//Send ready check to internet
			if (m_readyButton->getText() == L"READY")
				Client::getInstance()->setReady(true);
			else
				Client::getInstance()->setReady(false);
		}
	}
	if (Client::getInstance()->updateCountDown(dt)) {
		m_number = int(std::ceil(Client::getInstance()->c_matchStartTimerStartValue + 1));
	}

	if (Client::getInstance()->m_gameState == ClientGameState::countdown)
	{
		float x = (float)Graphics::getInstance()->getClientSize().x;
		float y = (float)Graphics::getInstance()->getClientSize().y;
		x = y * 16.0f / 9.0f;
		float xLeft = (float(Graphics::getInstance()->getClientSize().x) - x) * 0.5f;
		m_loadingImage->setAbsolutePosition(xLeft, xLeft + x, 0.0f, y);

		if (m_number > int(std::ceil(Client::getInstance()->m_matchStartTimer)))
		{
			m_number = int(std::ceil(Client::getInstance()->m_matchStartTimer));
			if (m_number > 1)
			{
				m_countDownSound.play();
			}
			else
			{
				m_countDownEndSound.play();
			}
			m_countDown->setText((std::to_wstring(m_number - 1)));
			m_countDown->setVisibility(true);
		}
	}
	else {
		m_countDown->setVisibility(false);
	}

	// -- Options --
	// setup tab interaction and animation
	{
		float2 mp((float)IO::get()->getMouseCoordinates().x, (float)IO::get()->getMouseCoordinates().y);
		float triggerRegionWidth = m_setupTabSectionSize.x + 160.f;
		m_setupTab_isOpen = Controls::usingGamePad() || (mp.x > 0 && mp.x < triggerRegionWidth); // if mouse within setting region

		m_setupTab_anim_timer = Clamp(m_setupTab_anim_timer + (float)dt * (m_setupTab_isOpen ? 1.0f : -1.0f), 0.0f, m_setupTab_anim_duration);
		float anim = m_setupTab_anim_timer / m_setupTab_anim_duration;
		float intensity = 1.5f;
		float anim_f = 1 - pow(cos((anim + 1) * 3.1415f * 0.5f) + 1, intensity);
		float2 pos = m_setupTabSection->getTranslation();
		pos.x = Map(anim_f, 0, 1, -m_setupTabSectionSize.x, 0);
		m_setupTabSection->setTranslation(pos);
	}

	bool openSettings = !Client::getInstance()->m_lobbySettings.lockedSettings;
	if (openSettings) {
		// settings open
		float2 size(160, 30 + 20);
		m_setupTabButton->setGridPosition(GridPosition(float2(), size, HorAlign::Left, VerAlign::Center));
		m_setupTabButton->setText(L"Settings");
	}
	else {
		// settings locked
		float2 size(160, 30 * 2 + 20);
		m_setupTabButton->setGridPosition(GridPosition(float2(), size, HorAlign::Left, VerAlign::Center));
		m_setupTabButton->setText(L"Settings (LOCKED)");
	}

	if (m_setupTabButton->checkMouseClick()) {
		m_setupTabSelection = SetupTabSelection::MatchSettings;
	}
	if (m_loadoutTabButton->checkMouseClick()) {
		m_setupTabSelection = SetupTabSelection::Loadout;
	}

	if (Client::getInstance()->m_gameState == ClientGameState::lobby) {

		m_setupTabContent->setVisibility(false);
		m_loadoutTabContent->setVisibility(false);
		switch (m_setupTabSelection)
		{
		case LobbyUIState::SetupTabSelection::MatchSettings:
			m_setupTabContent->setVisibility(true);
			updateSetupTab_matchSettings(dt);
			break;
		case LobbyUIState::SetupTabSelection::Loadout:
			m_loadoutTabContent->setVisibility(true);
			updateSetupTab_loadout(dt);
			break;
		}
	}
}

void LobbyUIState::draw()
{
}

void LobbyUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	bool teams = Client::getInstance()->m_teams;
	if (teams) {
		for (size_t i = 0; i < ARRAYSIZE(m_teamSections); i++)
			m_teamSections[i]->render();
	}
	else {
		m_playerListSection->render();
	}

	m_backButton->render();

	m_lobbyName->render();

	if (Client::getInstance()->m_gameState == ClientGameState::countdown || Client::getInstance()->m_gameState == ClientGameState::loadingGame)
	{

	}
	else
	{
		m_nameInput->render();

		m_readyButton->render();
		m_readyButtonSymbol->render();

		if (showColorOptions)
			m_colorSelectionSection->render();
	}

	m_playerQueueSection->render(D2D1::Matrix3x2F::Identity());


	//Render options
	m_setupTabSection->render(D2D1::Matrix3x2F::Identity());

	CommonMenuFoundation::drawUI_cursor();

	//Screen fade for countdown
	if (Client::getInstance()->m_gameState == ClientGameState::countdown || Client::getInstance()->m_gameState == ClientGameState::loadingGame)
	{
		float x = (float)Graphics::getInstance()->getClientSize().x;
		float y = (float)Graphics::getInstance()->getClientSize().y;
		m_blackImage->setAbsolutePosition(0.0f, x, 0.0f, y);
		m_blackImage->setOpacity((1.5f - (float)Client::getInstance()->m_matchStartTimer) / 1.25f);
		m_blackImage->render();
	}

	Graphics2D::EndDraw();
}

void LobbyUIState::play()
{
	/*if (Client::getInstance()->m_lobbyId == LOBBY_ID_NULL)
	{
		pop_one(false);
	}*/
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
	Client::getInstance()->resetReadySet();

	/*if (Client::getInstance()->m_gameState == ClientGameState::scoreboard && Client::getInstance()->m_playerStats.size() > 0)
	{
		push<ScoreUIState>();
	}*/

	{ // Setup tool selection
		PlayerLoadoutInfo& info = Client::getInstance()->getPlayerLoadoutInfo();
		selectInSelectors(m_toolSelectors_explosion, (UINT8)info.m_explosionToolType);
		selectInSelectors(m_toolSelectors_melee, (UINT8)info.m_meleeToolType);
		selectInSelectors(m_toolSelectors_movement, (UINT8)info.m_movementToolType);
		selectInSelectors(m_toolSelectors_scanner, (UINT8)info.m_scannerToolType);
	}
}

void LobbyUIState::pause()
{
}

void LobbyUIState::restart()
{
}
