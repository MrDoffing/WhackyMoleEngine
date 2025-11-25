#include "pch.h"
#include "LobbyV2UIState.h"
#include "Network.h"
#include "GamePadHandler.h"
#include "UITextFormats.h"
#include "IOHandler.h"
#include "_ShapeLib.h"
#include "AnimationObject.h"
#include "Controls.h"
#include "UIFonts.h"
#include "Localization.h"
#include "UIEvents.h"
#include "SettingsUIState.h"
#include <algorithm>
#include <cwctype>
#include <cmath>

void PlayerUI::setState(PlayerUI::State state) {
	switch (state)
	{
	case State::Ready:
		checkboxRectangle->setSolidFillColor(Color(0x72a934, 1.f));
		checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
		checkboxIcon->load(L"lobby_player_state_ready.png"); // only loads if new image
		checkboxIcon->setVisibility(true);
		colorRectangle->setVisibility(true);
		nameText->setVisibility(true);
		break;
	case State::Choosing:
		checkboxRectangle->setSolidFillColor(Color(0xf79615, 1.f));
		checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
		checkboxIcon->load(L"lobby_player_state_not_ready.png"); // only loads if new image
		checkboxIcon->setVisibility(true);
		colorRectangle->setVisibility(true);
		nameText->setVisibility(true);
		break;
	case State::NotReady:
		checkboxRectangle->setSolidFillColor(Color(0xe83b3b, 1.f));
		checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
		checkboxIcon->load(L"lobby_player_state_not_ready.png"); // only loads if new image
		checkboxIcon->setVisibility(true);
		colorRectangle->setVisibility(true);
		nameText->setVisibility(true);
		break;
	case State::Bot:
		checkboxRectangle->setSolidFillColor(Color(0x2d71b7, 1.f));
		checkboxRectangle->getOutlineBrush().setSolidColor(UIPalette::White);
		checkboxIcon->load(L"lobby_player_state_bot.png"); // only loads if new image
		checkboxIcon->setVisibility(true);
		colorRectangle->setVisibility(true);
		nameText->setVisibility(true);
		break;
	case State::Empty:
		checkboxRectangle->setSolidFillColor(Color(0x2b212a, 1.f));
		checkboxRectangle->getOutlineBrush().setSolidColor(Color(0x7f708a, 1.f));
		checkboxIcon->setVisibility(false);
		colorRectangle->setVisibility(false);
		nameText->setVisibility(false);
		break;
	}
}
void PlayerUI::setColor(ShapeLib::Mineral::ColorType colorType) {
	Color col1 = ShapeLib::Mineral::getPartColor(colorType, ShapeLib::Mineral::PartType::Right);
	Color col2 = ShapeLib::Mineral::getPartColor(colorType, ShapeLib::Mineral::PartType::Left);
	Color col3 = ShapeLib::Mineral::getPartColor(colorType, ShapeLib::Mineral::PartType::Top);
	D2D1_RECT_F rect = colorRectangle->getUIPosition().getRect();
	colorRectangle->getFillBrush().createLinearGradient(float2(rect.left, rect.top), float2(rect.left, rect.bottom), {
		D2D1::GradientStop(0.0f, D2D1::ColorF(col1.m_color, col1.m_opacity)),
		D2D1::GradientStop(0.5f, D2D1::ColorF(col2.m_color, col2.m_opacity)),
		D2D1::GradientStop(1.0f, D2D1::ColorF(col3.m_color, col3.m_opacity)),
		});
}

void PlayerUI::setHostIcon(bool isHost)
{
	if (isHost) {
		hostSymbol->setVisibility(true);
		const float offset = 15.0f;
		float hostWidth = hostSymbol->getUIPosition().getWidth();
		nameText->setUIPosition(UIPosition(nameStartRect.left + hostWidth + offset, nameStartRect.top, nameStartRect.right - hostWidth - offset, nameStartRect.bottom));
	}
	else {
		hostSymbol->setVisibility(false);
		nameText->setUIPosition(UIPosition(nameStartRect));
	}
}

PlayerUI::PlayerUI(UIPosition position) {
	setUIPosition(position);
	std::shared_ptr<UIGroup> cellGroup = std::make_shared<UIGroup>();
	UIComponent::addChild(cellGroup);
	this->group = cellGroup;
	const UIRect cellRect = UIRect(m_UIPosition.getRect());
	const float2 cellSize = cellRect.size();
	const float2 checkboxSize(27, 27);
	const UIRect checkboxRect = UIRect(cellRect.left, (cellRect.top + cellRect.bottom) / 2 - checkboxSize.y / 2, cellRect.left + checkboxSize.x, (cellRect.top + cellRect.bottom) / 2 + checkboxSize.y / 2).move(float2(12.f + (cellSize.y - checkboxSize.y) / 2, 0.f));
	{ // bounding area
		std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(cellRect));
		cellGroup->addChild(node);
		node->setSolidFillColor(UIPalette::V2::Transparent);
		this->cellBoundingArea = node;
	}
	{ // team color box
		D2D1_RECT_F rect = D2D1::RectF(cellRect.left, cellRect.top, cellRect.left + 12.f, cellRect.bottom);
		std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(rect));
		cellGroup->addChild(node);
		node->setSolidFillColor(Color(0x3d3445, 1.f));
		this->colorRectangle = node;
	}
	{ // checkbox
		D2D1_RECT_F rect = checkboxRect;
		std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(rect));
		cellGroup->addChild(node);
		this->checkboxRectangle = node;
		node->setSolidFillColor(UIPalette::DarkPurple);
		node->setSolidOutline(UIPalette::White, 3.f);
		node->setRoundness(2.f);
	}
	{ // icon
		D2D1_RECT_F rect = checkboxRect.inset(5.f);
		std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(rect), L"");
		cellGroup->addChild(node);
		this->checkboxIcon = node;
	}
	{ // host symbol
		float2 offset(40.0f, 0.0f);
		UIRect rect = D2D1::RectF(checkboxRect.left + offset.x, checkboxRect.top + offset.y, checkboxRect.right + offset.x, checkboxRect.bottom + offset.y);
		std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(rect), L"Host_Crown.svg");
		cellGroup->addChild(node);
		this->hostSymbol = node;
		node->setVisibility(false);
	}
	{ // name
		float2 pos(10 + 27 + 10 + 17 + 10, 0);
		float2 size = cellSize;
		this->nameStartRect = D2D1::RectF(cellRect.left + 60.f, cellRect.top, cellRect.right, cellRect.bottom);
		std::shared_ptr<Text> node = std::make_shared<Text>(
			UIPosition(nameStartRect),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), cellSize.y / 2, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			L"NAME");
		node->setLineBreakFormat(LineBreakFormat::Truncating);
		cellGroup->addChild(node);
		this->nameText = node;
		node->setColor(UIPalette::White);
	}
	{ // add bot button
		float shadowOffset = 5.f;
		float2 buttonSize(90, 27 - 4);
		UIRect buttonRect = UIRect(cellRect.right - buttonSize.x, (cellRect.top + cellRect.bottom) / 2 - buttonSize.y / 2, cellRect.right, (cellRect.top + cellRect.bottom) / 2 + buttonSize.y / 2).move(float2(-15.f, -shadowOffset / 2));
		{ // button
			std::shared_ptr<UIButton> node = std::make_shared<UIButton>(UIPosition(buttonRect));
			node->setEdgeRoundess(5.f);
			node->setShadowOffset(shadowOffset);
			node->setColor(UIPalette::V2::Blue, UIPalette::V2::DarkBlue, UIPalette::White);
			node->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.lobby.add_bot"));
			node->setVisibility(false);
			node->init();
			cellGroup->addChild(node);
			this->addBotButton = node;
		}
		{ // Symbol
			float2 size(23, 23);
			UIRect rect = UIRect(float2(), size, HorAlign::Right, VerAlign::Center).move(buttonRect.left - 10.f, buttonRect.center().y + shadowOffset / 2);
			std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(rect), L"Xbox_X.svg");
			cellGroup->addChild(node);
			this->addBotButtonSymbol = node;
		}
	}
	{ // kick button
		float shadowOffset = 5.f;
		float2 size(70, 27 - 4);
		D2D1_RECT_F rect = UIRect(cellRect.right - size.x, (cellRect.top + cellRect.bottom) / 2 - size.y / 2, cellRect.right, (cellRect.top + cellRect.bottom) / 2 + size.y / 2).move(float2(-15.f, -shadowOffset / 2));
		std::shared_ptr<UIButton> node = std::make_shared<UIButton>(UIPosition(rect));
		node->setEdgeRoundess(5.f);
		node->setShadowOffset(shadowOffset);
		node->setColor(UIPalette::V2::Red, UIPalette::V2::DarkRed, UIPalette::White);
		node->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.lobby.kick"));
		node->setVisibility(false);
		node->init();
		cellGroup->addChild(node);
		this->kickButton = node;
	}
	{ // loadout set
		std::shared_ptr<UIGroup> loadoutGroup = UIGroup::Create(cellGroup);
		this->loadoutSetGroup = loadoutGroup;
		loadoutGroup->setVisibility(false);
		UIRect loadoutItemRect = UIRect(-checkboxSize.x / 2, -checkboxSize.y / 2, checkboxSize.x / 2, checkboxSize.y / 2).move(float2(cellRect.right, (cellRect.top + cellRect.bottom) / 2));
		float itemStepOffset = 10;
		{ // Damage tool
			UIRect itemRect = loadoutItemRect.move(float2(checkboxSize.x / 2 + (-checkboxSize.x - itemStepOffset) * 3, 0));
			{ // Background
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
				loadoutGroup->addChild(node);
				node->setSolidFillColor(UIPalette::V2::DarkPurple);
				node->setSolidOutline(UIPalette::V2::White, 3.f);
				node->setRoundness(2.f);
			}
			{ // Icon
				std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(itemRect.inset(5.f)));
				loadoutGroup->addChild(node);
				this->loadoutDamageIcon = node;
				node->load(L"lobby_player_state_undecided.png");
			}
		}
		{ // Movement tool
			UIRect itemRect = loadoutItemRect.move(float2(checkboxSize.x / 2 + (-checkboxSize.x - itemStepOffset) * 2, 0));
			{ // Background
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
				loadoutGroup->addChild(node);
				node->setSolidFillColor(UIPalette::V2::DarkPurple);
				node->setSolidOutline(UIPalette::V2::White, 3.f);
				node->setRoundness(2.f);
			}
			{ // Icon
				std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(itemRect.inset(5.f)));
				loadoutGroup->addChild(node);
				this->loadoutMovementIcon = node;
				node->load(L"lobby_player_state_undecided.png");
			}
		}
		{ // Melee tool
			UIRect itemRect = loadoutItemRect.move(float2(checkboxSize.x / 2 + (-checkboxSize.x - itemStepOffset) * 1, 0));
			{ // Background
				std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
				loadoutGroup->addChild(node);
				node->setSolidFillColor(UIPalette::V2::DarkPurple);
				node->setSolidOutline(UIPalette::V2::White, 3.f);
				node->setRoundness(2.f);
			}
			{ // Icon
				std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(itemRect.inset(5.f)));
				loadoutGroup->addChild(node);
				this->loadoutMeleeIcon = node;
				node->load(L"lobby_player_state_undecided.png");
			}
		}
	}
}

void LobbyV2UIState::updateReadyButton(float dt)
{
	static int previousCount = MAXINT;

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();

	if (m_readyButtonInteractionTimer > m_readyButtonInteractionDelay)
	{
		m_isLocalPlayerReady = false;
		LobbyPlayerInfo localPlayerInfo;
		if (lobbyCom.getLobbyPlayer(Network::getInstance()->getSteamId(), localPlayerInfo))
		{
			if (m_isLocalPlayerReady != localPlayerInfo.m_readyState)
			{
				m_isLocalPlayerReady = localPlayerInfo.m_readyState;
				m_UIReadyButton->setPressed(m_isLocalPlayerReady); // toggle
				m_UIReadyButton->updateText(m_isLocalPlayerReady ? Localization::getWString(L"ui.lobby.unready") : Localization::getWString(L"ui.lobby.ready"));
			}
		}
			
	}
	else
		m_readyButtonInteractionTimer += dt;

	m_UIReadyTextCountdown->setVisibility(lobbyCom.isCountdownActive());
	m_UIReadyTextCountdown->setText(std::to_wstring(lobbyCom.getCountdown()));

	if (lobbyCom.isCountdownActive())
	{
		if (previousCount != lobbyCom.getCountdown())
		{
			previousCount = lobbyCom.getCountdown();
			if (lobbyCom.getCountdown() == 0)
				AudioController::getInstance()->quickPlay("lobby_countdown_start", 0.7f);
			else
				AudioController::getInstance()->quickPlay("lobby_countdown_count", 0.7f);
		}
	}
	else
		previousCount = MAXINT;

	// Check if local player is the last one not ready
	bool shouldOscillate = false;
	if (!m_isLocalPlayerReady)
	{
		const auto localId = Network::getInstance()->getSteamId();
		const auto& playerInfos = lobbyCom.getLobbyPlayers();

		bool foundOtherHuman = false;
		bool allOtherHumansReady = true;

		for (const auto& p : playerInfos)
		{
			if (p.m_steamId == localId || p.m_isBot) //Myself or a bot
				continue; //Skip

			foundOtherHuman = true;
			if (!p.m_readyState)
			{
				allOtherHumansReady = false;
				break;
			}
		}
		shouldOscillate = foundOtherHuman && allOtherHumansReady;
	}

	// Update ready button animation
	m_readyButtonAnimationTimer += dt;
	m_readyButtonAnimationSpeed = dt * m_readyButtonClickAnimationSpeed;
	if (shouldOscillate) {
		m_readyButtonAnimationSpeed = 10.0f;
		m_readyButtonClickAnimationSpeed = 0.8f;
	}
	float animation = Map(fmod(m_readyButtonAnimationTimer, 2.0f), 0.f, 2.f, 0.f, 1.f);
	float signAnimation = animation * DirectX::XM_PI * 4.0f;
	float rotation = sin(signAnimation) * m_readyButtonAnimationSpeed;
	m_UIReadyButton->setRotation(rotation);

	// Handle ready button interaction
	if (!m_groupMatchmakingWidget->checkMouseIntersection())
	{
		m_UIReadyButton->updateInteraction(dt);
		if ((m_UIReadyButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) || (GP::getInstance()->gamePadPressed(GamePadButton::A) && !m_exitPopup->isVisible())) {
			bool isReady = !m_UIReadyButton->isPressed();
			lobbyCom.requestReadyState(isReady);

			m_isLocalPlayerReady = isReady;
			m_readyButtonInteractionTimer = 0.0f;
			m_UIReadyButton->setPressed(m_isLocalPlayerReady); // toggle
			m_UIReadyButton->updateText(m_isLocalPlayerReady ? Localization::getWString(L"ui.lobby.unready") : Localization::getWString(L"ui.lobby.ready"));
		}
	}

	//Set controller button visibility
	m_UIReadyButtonSymbol->setVisibility(Controls::usingGamePad());
	m_lbButtonReference->setVisibility(Controls::usingGamePad());
	m_rbButtonReference->setVisibility(Controls::usingGamePad());
}

void LobbyV2UIState::updateColorPicker(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	const std::vector<LobbyPlayerInfo> playerInfos = lobbyCom.getLobbyPlayers();

	bool isWithinColorPicker = m_colorPickerBoundingArea->checkMouseIntersection() && !m_groupMatchmakingWidget->checkMouseIntersection();
	m_colorPickerAnim = Clamp<float>(m_colorPickerAnim + dt * (isWithinColorPicker ? 1 : -1), 0, m_colorPickerAnimMax);
	for (int i = 0; i < m_colorPickerShards.size(); i++)
	{
		ColorPickerShard& shard = m_colorPickerShards[i];
		bool isSelected = (i == m_colorPicker_selected);
		bool isHovered = shard.boundingBox->checkMouseIntersection();

		// movement
		auto playerIter = std::find_if(playerInfos.begin(), playerInfos.end(), [=](const LobbyPlayerInfo& info) { return info.m_steamId != Network::getInstance()->getSteamId() && info.m_playerColor == (TeamVariables::ColorType)i; });
		const bool shardAvailable = (playerIter == playerInfos.end());
		const bool shardActive = (m_colorPickerAnim > (0.5f + i) * (m_colorPickerAnimMax / m_colorPickerShards.size()));
		float desiredPos = (shardActive && shardAvailable ? (isHovered ? -2 * 60.f / 3 - 15.f - 10.f : -2 * 60.f / 3 - 15.f) : 0);
		shard.vel += (desiredPos - shard.pos) * dt * 250.f;
		shard.pos += shard.vel * dt;
		shard.vel = SmoothInterpolate(shard.vel, 0.f, 6.f, dt); // decrease velocity
		shard.partGroup->setScale(Saturate(Map(shard.pos, -2 * 60.f / 3 - 15.f, 0, 1.f, 0.7f)));
		if (shard.pos > 0.f) {
			shard.pos = 0.f;
			shard.vel = 0.f;
		}
		shard.partGroup->setTranslation(shard.partGroup->getTranslation().x, shard.pos);
		// selection
		if (shardAvailable && isHovered && IO::mousePressed(IO::LEFT)) {
			lobbyCom.requestColor((TeamVariables::ColorType)i);
			m_colorSelectSound.setVolume(1.0f);
			m_colorSelectSound.setPitch(0.5f + (float)i * 0.05f);

			// update mole color local
			m_colorPicker_selected = i;
			m_colorSelectSound.play();
			Color col = ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right);
			m_characterPreview.setColor(col);
			m_colorInteractionTimer = 0.0f;
		}
		{ // selected highlight behaviour
			shard.highlightOpacity = SmoothInterpolate(shard.highlightOpacity, isSelected ? 1.f : 0.f, 4.f, dt);
			shard.highlight->getFillBrush().setOpacity(shard.highlightOpacity);

			float3 topCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
			shard.partTop->setSolidFillColor(Color(topCol, 1.f));
			float3 rightCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
			shard.partRight->setSolidFillColor(Color(rightCol, 1.f));
			float3 leftCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
			shard.partLeft->setSolidFillColor(Color(leftCol, 1.f));
		}
	}
	// update mole color from network if it doesn't match local
	if (m_colorInteractionTimer > m_colorInteractionDelay) {
		LobbyPlayerInfo localLobbyPlayerInfo;
		if (lobbyCom.getLobbyPlayer(Network::getInstance()->getSteamId(), localLobbyPlayerInfo)) {
			int lobbyPlayerColor = (int)localLobbyPlayerInfo.m_playerColor;
			if (lobbyPlayerColor != m_colorPicker_selected) {
				m_colorPicker_selected = lobbyPlayerColor;
				// update mole color
				Color col = ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(m_colorPicker_selected), ShapeLib::Mineral::PartType::Right);
				m_characterPreview.setColor(col);
			}
		}
	}
	else
		m_colorInteractionTimer += dt;
}

void LobbyV2UIState::updateCharacterOverview(float dt)
{
	m_characterPreview.lockCameraOrbit(m_groupMatchmakingWidget->checkMouseIntersection());
	m_characterPreview.update(dt);

	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();

	for (int i = 0; i < m_damageToolDescriptions.size(); i++)
	{
		if (loadoutInfo.m_explosionToolType == m_damageToolDescriptions[i].type &&
			m_playerLoadoutDamageIcon->getFileName() != str2wstr(m_damageToolDescriptions[i].iconName))
		{
			m_playerLoadoutDamageIcon->load(str2wstr(m_damageToolDescriptions[i].iconName));
		}
	}

	for (int i = 0; i < m_movementToolDescriptions.size(); i++)
	{
		if (loadoutInfo.m_movementToolType == m_movementToolDescriptions[i].type &&
			m_playerLoadoutMovementIcon->getFileName() != str2wstr(m_movementToolDescriptions[i].iconName))
		{
			m_playerLoadoutMovementIcon->load(str2wstr(m_movementToolDescriptions[i].iconName));
		}
	}

	for (int i = 0; i < m_meleeToolDescriptions.size(); i++)
	{
		if (loadoutInfo.m_meleeToolType == m_meleeToolDescriptions[i].type &&
			m_playerLoadoutMeleeIcon->getFileName() != str2wstr(m_meleeToolDescriptions[i].iconName))
		{
			m_playerLoadoutMeleeIcon->load(str2wstr(m_meleeToolDescriptions[i].iconName));
		}
	}

}

void LobbyV2UIState::setupLobbyStateUI()
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	const LobbySettings& lobbySettings = lobbyCom.getLobbySettings();
	const std::vector<LobbyTeamInfo>& teamInfos = lobbyCom.getLobbyTeams();

	const size_t playerCapacity = GAME_MODE_INFO[(int)lobbySettings.gamemode].playerCapacity;
	const size_t teamCapacity = GAME_MODE_INFO[(int)lobbySettings.gamemode].teamCapacity;
	const size_t playerPerTeam = playerCapacity / teamCapacity;

	if (teamCapacity != teamInfos.size())
		return; // invalid team info

	const float outlineSize = 3.f;
	const int cellColumnCount = 2;
	const int cellRowCount = (int)lobbySettings.isTeams() ?
		(playerCapacity + teamCapacity) / cellColumnCount :
		playerCapacity / cellColumnCount;
	const float2 cellSize(500, 50);
	const float2 bodySize = cellSize * float2(cellColumnCount, (float)cellRowCount) + float2(outlineSize) * float2(cellColumnCount + 1, (float)cellRowCount + 1);
	const UIRect bodyRect = D2D1::RectF(-bodySize.x / 2, 0.f, bodySize.x / 2, bodySize.y);

	for (size_t i = 0; i < m_playerUIs.size(); i++)
		m_playerUIs[i].reset();
	m_lobbyStateContentGroup->clearChildren();

	m_lobbyStateUI->setUIPosition(UIPosition(bodyRect));

	{ // Body
		std::shared_ptr<UIGroup> bodyGroup = UIGroup::Create(m_lobbyStateContentGroup);

		for (size_t i = 0; i < cellRowCount + 1; i++)
		{
			D2D1_RECT_F rect = UIRect(bodyRect.left, bodyRect.top, bodyRect.right, bodyRect.top + outlineSize).move(float2(0, (outlineSize + cellSize.y) * i));
			std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(rect));
			bodyGroup->addChild(node);
			node->setSolidFillColor(Color(0x7f708a, 1.f));
		}
		for (size_t i = 0; i < cellColumnCount + 1; i++)
		{
			D2D1_RECT_F rect = UIRect(bodyRect.left, bodyRect.top, bodyRect.left + outlineSize, bodyRect.bottom).move(float2((outlineSize + cellSize.x) * i, 0));
			std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(rect));
			bodyGroup->addChild(node);
			node->setSolidFillColor(Color(0x7f708a, 1.f));
		}

		{ // invite button
			float shadowOffset = 5.f;
			float2 pos = bodyRect.edge(HorAlign::Center, VerAlign::Bottom) + float2(-125.f, 25.f - shadowOffset / 2);
			float2 size(100, 28);
			std::shared_ptr<UIButton> node = std::make_shared<UIButton>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
			node->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
			node->setEdgeRoundess(5.f);
			node->setShadowOffset(shadowOffset);
			node->setText(
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				Localization::getWString(L"ui.lobby.invite"));
			node->setColor(UIPalette::V2::Green, UIPalette::V2::DarkGreen, UIPalette::White);
			node->init();
			bodyGroup->addChild(node);
			m_lobbyState_inviteButton = node;
		}

		{ // Players
			const UIRect cellRect = UIRect(bodyRect.left, bodyRect.top, bodyRect.left + cellSize.x, bodyRect.top + cellSize.y);
			if (!lobbySettings.isTeams()) {
				for (int i = 0; i < m_playerUIs.size(); i++)
				{
					int columnI = i % cellColumnCount;
					int rowI = i / cellColumnCount;
					const UIRect rect = cellRect.move(float2(outlineSize) + float2((float)columnI, (float)rowI) * (cellSize + float2(outlineSize)));

					std::shared_ptr<PlayerUI> node = std::make_shared<PlayerUI>(UIPosition(rect));
					bodyGroup->addChild(node);
					m_playerUIs[i] = node;
					if (i >= playerCapacity)
						node->setVisibility(false);
				}
			}
			else {
				// teams
				size_t playerIdx = 0;
				for (size_t iTeam = 0; iTeam < teamCapacity; iTeam++)
				{
					const LobbyTeamInfo& teamInfo = teamInfos[iTeam];
					int teamColumnI = (int)iTeam % cellColumnCount;
					int teamRowI = ((int)iTeam / cellColumnCount) * ((int)playerPerTeam + 1);
					{ // team header
						const UIRect rect = cellRect.move(float2(outlineSize) + float2((float)teamColumnI, (float)teamRowI) * (cellSize + float2(outlineSize)));
						{ // background
							std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(rect));
							node->setSolidFillColor(TeamVariables::getTeamColor(teamInfo.m_teamColor));
							bodyGroup->addChild(node);
						}
						{ // team name
							{ // shadow
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(rect.move(10.f, 4.f)),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), rect.height() * 0.6f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									teamInfo.m_teamName);
								Color col = TeamVariables::getTeamColor(teamInfo.m_teamColor);
								float3 hsv = rgb2hsv(col.getRGB());
								hsv.z *= 0.5f;
								col = Color(hsv2rgb(hsv), col.m_opacity);
								node->setColor(col);
								bodyGroup->addChild(node);
							}
							{ // text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(rect.move(10.f, 0)),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), rect.height() * 0.6f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									teamInfo.m_teamName);
								bodyGroup->addChild(node);
							}
						}
						{ // refresh button
							const UIRect btnRect = UIRect(float2(rect.right, rect.center().y), float2(rect.height()), HorAlign::Right, VerAlign::Center).inset(rect.height() * 0.15f);
							{ // background
								std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(UIPosition(btnRect));
								Color col = TeamVariables::getTeamColor(teamInfo.m_teamColor);
								float3 hsv = rgb2hsv(col.getRGB());
								hsv.z *= 0.5f;
								col = Color(hsv2rgb(hsv), col.m_opacity);
								node->setSolidFillColor(col);
								bodyGroup->addChild(node);
							}
							{ // icon
								std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(btnRect.inset(5.f)));
								node->load(L"lobby_refresh.png");
								bodyGroup->addChild(node);
							}
						}
					}
					for (size_t iPlayer = 0; iPlayer < playerPerTeam; iPlayer++)
					{
						int columnI = teamColumnI;
						int rowI = teamRowI + (int)iPlayer + 1;
						const UIRect rect = cellRect.move(float2(outlineSize) + float2((float)columnI, (float)rowI) * (cellSize + float2(outlineSize)));

						std::shared_ptr<PlayerUI> node = std::make_shared<PlayerUI>(UIPosition(rect));
						bodyGroup->addChild(node);
						m_playerUIs[playerIdx] = node;
						playerIdx++;
					}
				}
			}
		}
	}
}

void LobbyV2UIState::updateLobbyStateUI()
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	const std::vector<LobbyTeamInfo>& teamInfos = lobbyCom.getLobbyTeams();
	const bool infoChanged = !(m_previousTeamsInfo == teamInfos);
	if (infoChanged) {
		m_previousTeamsInfo = teamInfos;
		setupLobbyStateUI();
	}
}

void LobbyV2UIState::updateLobbyPlayers(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	const std::vector<LobbyPlayerInfo> playerInfos = lobbyCom.getLobbyPlayers();
	const LobbySettings& lobbySettings = lobbyCom.getLobbySettings();
	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();

	const bool isTeams = lobbySettings.isTeams();

	const bool localPlayerIsLobbyOwner = (lobbyCom.getLobbyOwner() == Network::getInstance()->getSteamId());

	const size_t playerCapacity = GAME_MODE_INFO[(int)lobbySettings.gamemode].playerCapacity;
	const size_t teamCapacity = GAME_MODE_INFO[(int)lobbySettings.gamemode].teamCapacity;
	const size_t playerPerTeam = playerCapacity / teamCapacity;

	std::array<bool, MAX_PLAYERS_LOBBY> playerUIUpdated = { 0 };
	std::vector<size_t> headCount;
	for (size_t i = 0; i < teamCapacity; i++)
		headCount.push_back(0);
	for (size_t iPlayer = 0; iPlayer < playerInfos.size(); iPlayer++)
	{
		const LobbyPlayerInfo& playerInfo = playerInfos[iPlayer];
		const bool validPlayer = (playerInfo.m_teamIndex >= 0 && playerInfo.m_teamIndex < teamCapacity);
		if (validPlayer) {
			size_t playerUIIdx = 0;
			if (isTeams) {
				playerUIIdx = playerInfo.m_teamIndex * playerPerTeam + headCount[playerInfo.m_teamIndex];
			}
			else {
				playerUIIdx = iPlayer;
			}
			if (playerUIIdx >= MAX_PLAYERS_LOBBY)
				continue; // invalid index. Team is probably overflowing.
			headCount[playerInfo.m_teamIndex]++;
			playerUIUpdated[playerUIIdx] = true; // is updated
			PlayerUI& playerUI = *m_playerUIs[playerUIIdx];
			bool isLocalPlayer = (playerInfo.m_steamId == Network::getInstance()->getSteamId());
			if (playerInfo.m_isBot)
				playerUI.setState(PlayerUI::State::Bot);
			else
				playerUI.setState(playerInfo.m_readyState ? PlayerUI::State::Ready : PlayerUI::State::NotReady);
			if (playerInfo.m_steamId == lobbyCom.getLobbyOwner() && !playerInfo.m_isBot)
				playerUI.setHostIcon(true);
			else
				playerUI.setHostIcon(false);
			playerUI.setColor((ShapeLib::Mineral::ColorType)playerInfo.m_playerColor);
			if (playerUI.nameText->getText() != playerInfo.m_name)
				playerUI.nameText->setText(playerInfo.m_name);
			playerUI.loadoutSetGroup->setVisibility(isLocalPlayer);
			if (isLocalPlayer) {
				{ // update damage tool icon
					auto iterTool = std::find_if(m_damageToolDescriptions.begin(), m_damageToolDescriptions.end(), [&](const DamageToolDescription& desc) {
						return desc.type == loadoutInfo.m_explosionToolType;
						});
					playerUI.loadoutDamageIcon->load(iterTool == m_damageToolDescriptions.end() ? L"lobby_player_state_undecided.png" : str2wstr(iterTool->iconName));
				}
				{ // update movement tool icon
					auto iterTool = std::find_if(m_movementToolDescriptions.begin(), m_movementToolDescriptions.end(), [&](const MovementToolDescription& desc) {
						return desc.type == loadoutInfo.m_movementToolType;
						});
					playerUI.loadoutMovementIcon->load(iterTool == m_movementToolDescriptions.end() ? L"lobby_player_state_undecided.png" : str2wstr(iterTool->iconName));
				}
				{ // update melee tool icon
					auto iterTool = std::find_if(m_meleeToolDescriptions.begin(), m_meleeToolDescriptions.end(), [&](const MeleeToolDescription& desc) {
						return desc.type == loadoutInfo.m_meleeToolType;
						});
					playerUI.loadoutMeleeIcon->load(iterTool == m_meleeToolDescriptions.end() ? L"lobby_player_state_undecided.png" : str2wstr(iterTool->iconName));
				}
			}

			// Kick button behaviour
			// Note: Kick behaviour not supported in LobbyManager and is temporarily hidden
			if (localPlayerIsLobbyOwner) // only lobby owner can kick
			{
				playerUI.kickButton->updateInteraction(dt);
				playerUI.kickButton->setVisibility(playerUI.cellBoundingArea->checkMouseIntersection() && !isLocalPlayer);
				if (playerUI.kickButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
					// kick player
					if (playerInfo.m_isBot) {
						lobbyCom.requestKickBot(playerInfo.m_name);
					}
					else {
						lobbyCom.requestKickPlayer(playerInfo.m_steamId);
					}
				}
			}
			else
				playerUI.kickButton->setVisibility(false);

			playerUI.addBotButton->setVisibility(false);
			playerUI.addBotButtonSymbol->setVisibility(false);
		}
	}
	// reset empty player slots
	bool firstEmpty = true;
	for (size_t i = 0; i < playerUIUpdated.size(); i++) {
		if (playerUIUpdated[i])
			continue; // has player in slot
		PlayerUI& playerUI = *m_playerUIs[i];
		playerUI.setState(PlayerUI::State::Empty);

		if (firstEmpty) {
			firstEmpty = false;
			playerUI.addBotButton->setVisibility(true); // first empty shall have add bot button
			playerUI.addBotButtonSymbol->setVisibility(Controls::usingGamePad());
			playerUI.kickButton->setVisibility(false);
			playerUI.loadoutSetGroup->setVisibility(false);
			playerUI.setHostIcon(false);

			if (!m_groupMatchmakingWidget->checkMouseIntersection())
			{
				playerUI.addBotButton->updateInteraction(dt);
				if (playerUI.addBotButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
					lobbyCom.requestBot();
				}
			}
		}
		else {
			playerUI.addBotButton->setVisibility(false);
			playerUI.addBotButtonSymbol->setVisibility(false);
		}
	}

	const bool showInviteButton = (lobbyManager.getType() == LobbyMatchType::Online);
	m_lobbyState_inviteButton->setVisibility(showInviteButton);
	if (m_lobbyState_inviteButton->isVisible()) {
		m_lobbyState_inviteButton->updateInteraction(dt);
		if (m_lobbyState_inviteButton->checkMouseIntersection() && IO::mousePressed(IO::MouseButton::LEFT)) {
			if (lobbyManager.canSendInvite())
				lobbyManager.inviteToMatchLobby();
			else
				m_lobbyState_inviteButton->setPressed(false);
		}
	}
}

int LobbyV2UIState::getUnlockProgress_damage(ExplosionToolType type)
{
	int progress = 0;

	switch (type)
	{
	case ExplosionToolType::Dynamite:
		progress = 100;
		break;
	case ExplosionToolType::RocketLauncher:
		progress = int(100.f * Network::getInstance()->getStatsManager().getAchievementProgress(StatsManager::Achievement::unlock_rocket));
		break;
	case ExplosionToolType::MagneticBomb:
		progress = int(100.f * Network::getInstance()->getStatsManager().getAchievementProgress(StatsManager::Achievement::unlock_magnetic_bomb));
		break;
	case ExplosionToolType::DetonableSticky:
		progress = int(100.f * Network::getInstance()->getStatsManager().getAchievementProgress(StatsManager::Achievement::unlock_detonable_bomb));
		break;
	}

	progress = Clamp<int>(progress, 0, 100);

	return progress;
}

int LobbyV2UIState::getUnlockProgress_movement(MovementToolType type)
{
	int progress = 0;

	switch (type)
	{
	case MovementToolType::Grapple:
		progress = 100;
		break;
	case MovementToolType::Jetpack:
		progress = 0;
		break;
	}

	progress = Clamp<int>(progress, 0, 100);

	return progress;
}

int LobbyV2UIState::getUnlockProgress_melee(MeleeToolType type)
{
	int progress = 0;

	switch (type)
	{
	case MeleeToolType::Pickaxe:
		progress = 100;
		break;
	case MeleeToolType::Shovel:
		progress = int(100.f * Network::getInstance()->getStatsManager().getAchievementProgress(StatsManager::Achievement::unlock_shovel));
		break;
	case MeleeToolType::Drill:
		progress = int(100.f * Network::getInstance()->getStatsManager().getAchievementProgress(StatsManager::Achievement::unlock_drill));
		break;
	}

	progress = Clamp<int>(progress, 0, 100);

	return progress;
}

int LobbyV2UIState::getUnlockProgress_hats(HatType type)
{
	int progress = 0;

	switch (type)
	{
	case HatType::MiningHelmet:
		progress = 100;
		break;
	case HatType::TopHat:
		progress = 0;
		break;
	case HatType::PartyHat:
		progress = 0;
		break;
	case HatType::DunceCap:
		progress = 0;
		break;
	}

	progress = Clamp<int>(progress, 0, 100);

	return progress;
}

void LobbyV2UIState::setActiveSetupTab(SetupTabs tab)
{
	if ((size_t)tab < m_setupTabContent.size() && m_setupTabContent[(int)tab] != nullptr) {
		m_setupTabContent[(int)m_activeSetupTab]->setVisibility(false); // hide previous
		m_setupTabButtons[(int)m_activeSetupTab]->setPressed(false);
		m_activeSetupTab = tab;
		m_setupTabContent[(int)m_activeSetupTab]->setVisibility(true); // show new
		m_setupTabButtons[(int)m_activeSetupTab]->setPressed(true);
	}
}

void LobbyV2UIState::updateSetupTabLogic(float dt)
{
	SetupTabs currentTab = m_activeSetupTab;

	// Handle setup tabs
	for (size_t i = 0; i < m_setupTabButtons.size(); i++)
	{
		const auto& button = m_setupTabButtons[i];

		if (!m_groupMatchmakingWidget->checkMouseIntersection())
		{
			button->updateInteraction(dt);
			if (button->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
				setActiveSetupTab((SetupTabs)i);
			}
		}
	}

	if (GP::getInstance()->gamePadPressed(GamePadButton::LB)) {
		SetupTabs previousTab = (SetupTabs)((int)m_activeSetupTab == 0 ? (int)SetupTabs::LENGTH - 1 : (int)m_activeSetupTab - 1);
		setActiveSetupTab(previousTab);
	}
	if (GP::getInstance()->gamePadPressed(GamePadButton::RB)) {
		SetupTabs nextTab = (SetupTabs)((int)m_activeSetupTab == (int)SetupTabs::LENGTH - 1 ? 0 : (int)m_activeSetupTab + 1);
		setActiveSetupTab(nextTab);
	}

	if (currentTab != m_activeSetupTab)
	{
		if (m_activeSetupTab == LobbyV2UIState::SetupTabs::Damage)
			m_characterPreview.swapToolToExplosive();
		else if (m_activeSetupTab == LobbyV2UIState::SetupTabs::Melee)
			m_characterPreview.swapToolToMelee();
	}

	if (!m_groupMatchmakingWidget->checkMouseIntersection())
	{
		// Update settings tab
		switch (m_activeSetupTab)
		{
		case LobbyV2UIState::SetupTabs::Settings:
			updateSetupTab_settings(dt);
			break;
		case LobbyV2UIState::SetupTabs::Damage:
			updateSetupTab_damage(dt);
			break;
		case LobbyV2UIState::SetupTabs::Movement:
			updateSetupTab_movement(dt);
			break;
		case LobbyV2UIState::SetupTabs::Melee:
			updateSetupTab_melee(dt);
			break;
		case LobbyV2UIState::SetupTabs::Hats:
			updateSetupTab_hats(dt);
			break;
		}
	}
}

void LobbyV2UIState::updateSetupTab_settings(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	const bool isSettingsLocked = lobbyCom.isSettingsLocked() || (m_lobbySettings_local.settingLocked && !lobbyCom.isLobbyOwner());

	m_settingsTab_contentList->updateInteraction(dt);

	LobbySettings newLobbySettings = m_lobbySettings_local; // ui operates within local context

	m_settingsTab_lockedScreen->setVisibility(isSettingsLocked);

	bool settingsReverted = false;

	m_settingsTab.lockSettingsGreyout->setVisibility(!lobbyCom.isLobbyOwner());

	if (!isSettingsLocked || m_settingsTab_firstToolUpdate) {
		m_settingsTab_firstToolUpdate = false;

		if (lobbyCom.isLobbyOwner())
		{
			m_settingsTab.lockSettings->updateInteraction(dt);
			if (m_settingsTab.lockSettings->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
				m_settingsTab.lockSettings->setPressed(true);
				newLobbySettings.settingLocked = !m_lobbySettings_local.settingLocked;
				if (newLobbySettings.settingLocked)
				{
					m_settingsTab.lockSettings->updateText(Localization::getWString(L"ui.common.locked"));
				}
				else
				{
					m_settingsTab.lockSettings->updateText(Localization::getWString(L"ui.common.unlocked"));
				}
			}
			else
				m_settingsTab.lockSettings->setPressed(false);
		}
		else
			m_settingsTab.lockSettings->setPressed(false);

		if (m_settingsTab.gamemode->updateInteraction(dt)) {
			GameModeType gamemode = (GameModeType)(m_settingsTab.gamemode->getSelectedIdx() + 1); // None type is not a valid selection
			newLobbySettings.gamemode = gamemode;
		}
		if (m_settingsTab.gameTime->updateInteraction(dt)) {
			newLobbySettings.gameTime = m_settingsTab.gameTime->getValue();
		}
		if (m_settingsTab.pointToWin->updateInteraction(dt)) {
			newLobbySettings.pointsGoal = m_settingsTab.pointToWin->getValue();
		}
		if (m_settingsTab.numberOfCarts->updateInteraction(dt)) {
			newLobbySettings.numberOfCarts = m_settingsTab.numberOfCarts->getValue();
		}
		if (m_settingsTab.pointsPerCart->updateInteraction(dt)) {
			newLobbySettings.pointsPerCart = m_settingsTab.pointsPerCart->getValue();
		}
		if (m_settingsTab.cartRespawnTime->updateInteraction(dt)) {
			newLobbySettings.cartRespawnTime = m_settingsTab.cartRespawnTime->getValue();
		}
		if (m_settingsTab.larryCount->updateInteraction(dt)) {
			newLobbySettings.wormCount = m_settingsTab.larryCount->getValue();
		}
		if (m_settingsTab.minerals->updateInteraction(dt)) {
			newLobbySettings.mineralDensity = m_lobbySettings_mineralDensityValues[m_settingsTab.minerals->getSelectedIdx()].value;
		}
		if (m_settingsTab.mapSize->updateInteraction(dt)) {
			newLobbySettings.mapsize = m_lobbySettings_mapSizeValues[m_settingsTab.mapSize->getSelectedIdx()].value;
		}
		if (m_settingsTab.hotspots->updateInteraction(dt)) {
			newLobbySettings.hotSpotFrequency = m_lobbySettings_hotspotFrequencyValues[m_settingsTab.hotspots->getSelectedIdx()].value;
		}
		if (m_settingsTab.powerups->updateInteraction(dt)) {
			newLobbySettings.powerUpFrequency = m_lobbySettings_powerupFrequencyValues[m_settingsTab.powerups->getSelectedIdx()].value;
		}

		m_settingsTab.resetButton->updateInteraction(dt);
		if (m_settingsTab.resetButton->checkMouseIntersection() && IO::mousePressed(IO::LEFT)) {
			m_settingsTab.resetButton->setPressed(true);
			bool settingsLockedOld = newLobbySettings.settingLocked;
			const LobbySettings defaultSettings;
			newLobbySettings = defaultSettings;
			newLobbySettings.settingLocked = settingsLockedOld;
			settingsReverted = true;
		}
		else
			m_settingsTab.resetButton->setPressed(false);
	}

	if (newLobbySettings != m_lobbySettings_local) {
		m_lobbySettings_local = newLobbySettings;
		lobbyCom.requestSettings(newLobbySettings); // sync new settings

		if (settingsReverted)
			setLocalSettings(m_lobbySettings_local); // Update local UI
	}
}

void LobbyV2UIState::updateSetupTab_damage(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();

	ExplosionToolType currentlySelectedType = loadoutInfo.m_explosionToolType;

	auto iterTool = std::find_if(m_damageToolDescriptions.begin(), m_damageToolDescriptions.end(), [&](const DamageToolDescription& desc) {
		return desc.type == loadoutInfo.m_explosionToolType;
		});
	const size_t damageToolSelected = (iterTool == m_damageToolDescriptions.end() ? 0 : iterTool - m_damageToolDescriptions.begin());

	int currentIndex = m_damageToolVisible;
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_LEFT)) {
		if (currentIndex - 1 >= 0) {
			currentIndex--;
			setVisibleDamageTool(currentIndex);
		}
	}
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_RIGHT)) {
		if (currentIndex + 1< m_damageToolDescriptions.size()) {
			currentIndex++;
			setVisibleDamageTool(currentIndex);
		}
	}

	bool isHoveringAnyTool = false;
	for (size_t i = 0; i < m_damageTools_listComponents.size(); i++)
	{
		DamageToolDescription& description = m_damageToolDescriptions[i];
		ToolListComponents& components = m_damageTools_listComponents[i];

		if (description.isLocked && Network::getInstance()->getStatsManager().getAchievement(description.unlockAchievement))
			description.isLocked = false;

		components.greyout->setVisibility(description.isLocked);
		components.lockIcon->setVisibility(description.isLocked);

		bool isSelected = (damageToolSelected == i);
		bool isHovering = (!Controls::usingGamePad() && components.boundingArea->checkMouseIntersection()) || (Controls::usingGamePad() && currentIndex == i);
		if (isHovering) {
			isHoveringAnyTool = true;
			setVisibleDamageTool(i);
		}
		if (isHovering && (IO::mousePressed(IO::LEFT) || GP::getInstance()->gamePadPressed(GamePadButton::Y)) && !description.isLocked) {
			loadoutInfo.m_explosionToolType = description.type;
		}
		const Color defaultColor = Color(0x6b6478, 1.f);
		const Color hoverColor = Color(0x403C48, 1.f);
		const Color selectedColor = Color(0xf79617, 1.f);
		if (isSelected)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), selectedColor.getRGBA(), 8.f, dt));
		else if (isHovering)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), hoverColor.getRGBA(), 8.f, dt));
		else
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), defaultColor.getRGBA(), 8.f, dt));
		components.highlight->getOutlineBrush().setSolidColor(components.highlightColor);
		{ // handle icon hovering animation
			if (description.isLocked)
			{
				float scale = components.lockIcon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.05f : 1.f, 8.f, dt);
				components.lockIcon->setScale(scale);
			}
			else
			{
				float scale = components.icon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.1f : 1.f, 8.f, dt);
				components.icon->setScale(scale);
			}
		}

		if (Controls::usingGamePad())
			components.controlerSelectIcon->setVisibility(isHovering);
	}
	if (!isHoveringAnyTool) {
		setVisibleDamageTool(damageToolSelected);
	}
	m_damageToolList->updateInteraction(dt);

	if (currentlySelectedType != loadoutInfo.m_explosionToolType) {
		m_toolSelectSound.play();
		m_characterPreview.setExplosionTool(loadoutInfo.m_explosionToolType);
	}
}

void LobbyV2UIState::updateSetupTab_movement(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();

	MovementToolType currentlySelectedType = loadoutInfo.m_movementToolType;

	auto iterTool = std::find_if(m_movementToolDescriptions.begin(), m_movementToolDescriptions.end(), [&](const MovementToolDescription& desc) {
		return desc.type == loadoutInfo.m_movementToolType;
		});
	const size_t movementToolSelected = (iterTool == m_movementToolDescriptions.end() ? 0 : iterTool - m_movementToolDescriptions.begin());

	int currentIndex = m_movementToolVisible;
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_LEFT)) {
		if (currentIndex - 1 >= 0) {
			currentIndex--;
			setVisibleMovementTool(currentIndex);
		}
	}
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_RIGHT)) {
		if (currentIndex + 1 < m_movementToolDescriptions.size()) {
			currentIndex++;
			setVisibleMovementTool(currentIndex);
		}
	}

	bool isHoveringAnyTool = false;
	for (size_t i = 0; i < m_movementTools_listComponents.size(); i++)
	{
		MovementToolDescription& description = m_movementToolDescriptions[i];
		ToolListComponents& components = m_movementTools_listComponents[i];

		if (description.isLocked && Network::getInstance()->getStatsManager().getAchievement(description.unlockAchievement))
			description.isLocked = false;

		components.greyout->setVisibility(description.isLocked);
		components.lockIcon->setVisibility(description.isLocked);

		bool isSelected = (movementToolSelected == i);
		bool isHovering = (!Controls::usingGamePad() && components.boundingArea->checkMouseIntersection()) || (Controls::usingGamePad() && currentIndex == i);
		if (isHovering) {
			isHoveringAnyTool = true;
			setVisibleMovementTool(i);
		}
		if (isHovering && (IO::mousePressed(IO::LEFT) || GP::getInstance()->gamePadPressed(GamePadButton::Y)) && !description.isLocked) {
			loadoutInfo.m_movementToolType = description.type;
		}
		const Color defaultColor = Color(0x6b6478, 1.f);
		const Color hoverColor = Color(0x403C48, 1.f);
		const Color selectedColor = Color(0xf79617, 1.f);
		if (isSelected)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), selectedColor.getRGBA(), 8.f, dt));
		else if (isHovering)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), hoverColor.getRGBA(), 8.f, dt));
		else
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), defaultColor.getRGBA(), 8.f, dt));
		components.highlight->getOutlineBrush().setSolidColor(components.highlightColor);
		{ // handle icon hovering animation
			if (description.isLocked)
			{
				float scale = components.lockIcon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.05f : 1.f, 8.f, dt);
				components.lockIcon->setScale(scale);
			}
			else
			{
				float scale = components.icon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.1f : 1.f, 8.f, dt);
				components.icon->setScale(scale);
			}
		}
		if (!isHoveringAnyTool) {
			setVisibleMovementTool(movementToolSelected);
		}

		if (Controls::usingGamePad())
			components.controlerSelectIcon->setVisibility(isHovering);
	}
	m_movementToolList->updateInteraction(dt);

	if (currentlySelectedType != loadoutInfo.m_movementToolType) {
		m_toolSelectSound.play();
		m_characterPreview.setMovementTool(loadoutInfo.m_movementToolType);
	}
}

void LobbyV2UIState::updateSetupTab_melee(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();

	MeleeToolType currentlySelectedType = loadoutInfo.m_meleeToolType;

	auto iterTool = std::find_if(m_meleeToolDescriptions.begin(), m_meleeToolDescriptions.end(), [&](const MeleeToolDescription& desc) {
		return desc.type == loadoutInfo.m_meleeToolType;
		});
	const size_t meleeToolSelected = (iterTool == m_meleeToolDescriptions.end() ? 0 : iterTool - m_meleeToolDescriptions.begin());

	int currentIndex = m_meleeToolVisible;
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_LEFT)) {
		if (currentIndex - 1>= 0) {
			currentIndex--;
			setVisibleMeleeTool(currentIndex);
		}
	}
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_RIGHT)) {
		if (currentIndex + 1 < m_meleeToolDescriptions.size()) {
			currentIndex++;
			setVisibleMeleeTool(currentIndex);
		}
	}

	bool isHoveringAnyTool = false;
	for (size_t i = 0; i < m_meleeTools_listComponents.size(); i++)
	{
		MeleeToolDescription& description = m_meleeToolDescriptions[i];
		ToolListComponents& components = m_meleeTools_listComponents[i];

		if (description.isLocked && Network::getInstance()->getStatsManager().getAchievement(description.unlockAchievement))
			description.isLocked = false;

		components.greyout->setVisibility(description.isLocked);
		components.lockIcon->setVisibility(description.isLocked);

		bool isSelected = (meleeToolSelected == i);
		bool isHovering = (!Controls::usingGamePad() && components.boundingArea->checkMouseIntersection()) || (Controls::usingGamePad() && currentIndex == i);
		if (isHovering) {
			isHoveringAnyTool = true;
			setVisibleMeleeTool(i);
		}
		if (isHovering && (IO::mousePressed(IO::LEFT) || GP::getInstance()->gamePadPressed(GamePadButton::Y)) && !description.isLocked) {
			loadoutInfo.m_meleeToolType = description.type;
		}
		const Color defaultColor = Color(0x6b6478, 1.f);
		const Color hoverColor = Color(0x403C48, 1.f);
		const Color selectedColor = Color(0xf79617, 1.f);
		if (isSelected)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), selectedColor.getRGBA(), 8.f, dt));
		else if (isHovering)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), hoverColor.getRGBA(), 8.f, dt));
		else
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), defaultColor.getRGBA(), 8.f, dt));
		components.highlight->getOutlineBrush().setSolidColor(components.highlightColor);
		{ // handle icon hovering animation
			if (description.isLocked)
			{
				float scale = components.lockIcon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.05f : 1.f, 8.f, dt);
				components.lockIcon->setScale(scale);
			}
			else
			{
				float scale = components.icon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.1f : 1.f, 8.f, dt);
				components.icon->setScale(scale);
			}
		}

		if (Controls::usingGamePad())
			components.controlerSelectIcon->setVisibility(isHovering);
	}
	if (!isHoveringAnyTool) {
		setVisibleMeleeTool(meleeToolSelected);
	}
	m_meleeToolList->updateInteraction(dt);

	if (currentlySelectedType != loadoutInfo.m_meleeToolType) {
		m_toolSelectSound.play();
		m_characterPreview.setMeleeTool(loadoutInfo.m_meleeToolType);
	}
}

void LobbyV2UIState::updateSetupTab_hats(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();

	HatType currentlySelectedType = loadoutInfo.m_hatType;

	auto iterTool = std::find_if(m_hatDescriptions.begin(), m_hatDescriptions.end(), [&](const HatDescription& desc) {
		return desc.type == loadoutInfo.m_hatType;
		});
	const size_t hatSelected = (iterTool == m_hatDescriptions.end() ? 0 : iterTool - m_hatDescriptions.begin());

	int currentIndex = m_hatsVisible;
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_LEFT)) {
		if (currentIndex - 1 >= 0) {
			currentIndex--;
			setVisibleHat(currentIndex);
		}
	}
	if (GP::getInstance()->gamePadPressed(GamePadButton::D_RIGHT)) {
		if (currentIndex + 1 < m_hatDescriptions.size()) {
			currentIndex++;
			setVisibleHat(currentIndex);
		}
	}

	bool isHoveringAnyHat = false;
	for (size_t i = 0; i < m_hat_listComponents.size(); i++)
	{
		HatDescription& description = m_hatDescriptions[i];
		ToolListComponents& components = m_hat_listComponents[i];

		if (description.isLocked && Network::getInstance()->getStatsManager().getAchievement(description.unlockAchievement))
			description.isLocked = false;

		components.greyout->setVisibility(description.isLocked);
		components.lockIcon->setVisibility(description.isLocked);

		bool isSelected = (hatSelected == i);
		bool isHovering = (!Controls::usingGamePad() && components.boundingArea->checkMouseIntersection()) || (Controls::usingGamePad() && currentIndex == i);
		if (isHovering) {
			isHoveringAnyHat = true;
			setVisibleHat(i);
		}
		if (isHovering && (IO::mousePressed(IO::LEFT) || GP::getInstance()->gamePadPressed(GamePadButton::Y)) && !description.isLocked) {
			loadoutInfo.m_hatType = description.type;
		}
		const Color defaultColor = Color(0x6b6478, 1.f);
		const Color hoverColor = Color(0x403C48, 1.f);
		const Color selectedColor = Color(0xf79617, 1.f);
		if (isSelected)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), selectedColor.getRGBA(), 8.f, dt));
		else if (isHovering)
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), hoverColor.getRGBA(), 8.f, dt));
		else
			components.highlightColor = Color(SmoothInterpolate(components.highlightColor.getRGBA(), defaultColor.getRGBA(), 8.f, dt));
		components.highlight->getOutlineBrush().setSolidColor(components.highlightColor);
		{ // handle icon hovering animation
			if (description.isLocked)
			{
				float scale = components.lockIcon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.05f : 1.f, 8.f, dt);
				components.lockIcon->setScale(scale);
			}
			else
			{
				float scale = components.icon->getScale().x;
				scale = SmoothInterpolate(scale, isHovering ? 1.1f : 1.f, 8.f, dt);
				components.icon->setScale(scale);
			}
		}

		if (Controls::usingGamePad())
			components.controlerSelectIcon->setVisibility(isHovering);
	}
	if (!isHoveringAnyHat) {
		setVisibleHat(hatSelected);
	}
	m_hatList->updateInteraction(dt);

	if (currentlySelectedType != loadoutInfo.m_hatType) {
		m_toolSelectSound.play();
		m_characterPreview.setHat(loadoutInfo.m_hatType);
	}
}

void LobbyV2UIState::updateLobbySettings(float dt)
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();

	// Note: update local ui when settings have changed and local settings dont match
	const LobbySettings& incomingLobbySettings = lobbyCom.getLobbySettings();
	if (m_lobbySettings_previousIncoming != incomingLobbySettings) {
		if (m_lobbySettings_previousIncoming.gamemode != incomingLobbySettings.gamemode) {
			setupLobbyStateUI();
		}
		m_lobbySettings_previousIncoming = incomingLobbySettings;

		if (m_lobbySettings_local != incomingLobbySettings) {
			// update local ui
			setLocalSettings(incomingLobbySettings);
		}
	}
}

void LobbyV2UIState::setLocalSettings(const LobbySettings& lobbySettings)
{
	m_lobbySettings_local = lobbySettings;

	if (lobbySettings.settingLocked)
	{
		m_settingsTab.lockSettings->updateText(Localization::getWString(L"ui.common.locked"));
	}
	else
	{
		m_settingsTab.lockSettings->updateText(Localization::getWString(L"ui.common.unlocked"));
	}
	if (lobbySettings.gamemode != GameModeType::None) { // is valid game mode
		size_t gamemodeIdx = (size_t)lobbySettings.gamemode - 1; // None type is not a valid selection
		m_settingsTab.gamemode->setSelectedIdx(gamemodeIdx);
	}
	else {
		m_settingsTab.gamemode->setSelectedIdx(0); // reset
	}
	m_settingsTab.gameTime->setValue(lobbySettings.gameTime);
	m_settingsTab.pointToWin->setValue(lobbySettings.pointsGoal);
	m_settingsTab.numberOfCarts->setValue(lobbySettings.numberOfCarts);
	m_settingsTab.pointsPerCart->setValue(lobbySettings.pointsPerCart);
	m_settingsTab.cartRespawnTime->setValue(lobbySettings.cartRespawnTime);
	m_settingsTab.larryCount->setValue(lobbySettings.wormCount);

	{
		auto setSelectedIdx = [&] <typename Option> (const std::shared_ptr<UIFlipSelector>&elementUI, const std::vector<Option>&options, const auto& compareValue) {
			// in options, find index where option.value == compareValue
			auto iter = std::ranges::find(options, compareValue, &Option::value);
			elementUI->setSelectedIdx(iter == options.end() ? 0 : iter - options.begin());
		};
		setSelectedIdx(m_settingsTab.minerals, m_lobbySettings_mineralDensityValues, lobbySettings.mineralDensity);
		setSelectedIdx(m_settingsTab.mapSize, m_lobbySettings_mapSizeValues, lobbySettings.mapsize);
		setSelectedIdx(m_settingsTab.hotspots, m_lobbySettings_hotspotFrequencyValues, lobbySettings.hotSpotFrequency);
		setSelectedIdx(m_settingsTab.powerups, m_lobbySettings_powerupFrequencyValues, lobbySettings.powerUpFrequency);
	}

}

void LobbyV2UIState::setVisibleDamageTool(size_t index)
{
	if (index >= m_damageToolDescriptions.size())
		return;
	if (m_damageToolVisible != index) {
		m_damageToolVisible = index;
		DamageToolDescription desc = m_damageToolDescriptions[index];
		m_damageTools_descComponents.title->setText(desc.name);
		m_damageTools_descComponents.description->setText(desc.description);
		m_damageTools_descComponents.icon->load(str2wstr(desc.iconName));
		m_damageTools_descComponents.unlockDescription->setText(desc.unlockDescription);

		int progress = getUnlockProgress_damage(desc.type);
		UIPosition progressBar = m_damageTools_descComponents.progressBarFull->getUIPosition();
		UIPosition newProgress = UIPosition(
			float2(progressBar.getLeftEdge(), progressBar.getCenter().y),
			float2(Lerp(0.0f, progressBar.getSize().x, (float)progress / 100.f), progressBar.getSize().y),
			HorAlign::Left, VerAlign::Center
		);
		m_damageTools_descComponents.progressBarFill->setUIPosition(newProgress);
		m_damageTools_descComponents.progressText->setText(std::to_wstring(progress) + L"%");
		m_damageTools_descComponents.progressGroup->setVisibility(desc.hasAchievementProgressBar);

		for (size_t i = 0; i < m_damageTools_descComponents.damagePins.size(); i++)
		{
			int statIndex = (int)m_damageTools_descComponents.damagePins.size() - (int)i;
			bool visible = (statIndex <= desc.damageStat);
			m_damageTools_descComponents.damagePins[i]->setVisibility(visible);
		}

		m_damageTools_descComponents.statType->setText(desc.statType);
		m_damageTools_descComponents.statMovement->setText(desc.statMovement);
		m_damageTools_descComponents.statDetonation->setText(desc.statDetonation);
		m_damageTools_descComponents.lockedGroup->setVisibility(desc.isLocked);
		m_damageTools_descComponents.unlockedGroup->setVisibility(!desc.isLocked);
	}
}

void LobbyV2UIState::setVisibleMovementTool(size_t index)
{
	if (index >= m_movementToolDescriptions.size())
		return;
	if (m_movementToolVisible != index) {
		m_movementToolVisible = index;
		MovementToolDescription desc = m_movementToolDescriptions[index];
		m_movementTools_descComponents.title->setText(desc.name);
		m_movementTools_descComponents.description->setText(desc.description);
		m_movementTools_descComponents.icon->load(str2wstr(desc.iconName));
		m_movementTools_descComponents.unlockDescription->setText(desc.unlockDescription);

		int progress = getUnlockProgress_movement(desc.type);
		UIPosition progressBar = m_movementTools_descComponents.progressBarFull->getUIPosition();
		UIPosition newProgress = UIPosition(
			float2(progressBar.getLeftEdge(), progressBar.getCenter().y),
			float2(Lerp(0.0f, progressBar.getSize().x, (float)progress / 100.f), progressBar.getSize().y),
			HorAlign::Left, VerAlign::Center
		);
		m_movementTools_descComponents.progressBarFill->setUIPosition(newProgress);
		m_movementTools_descComponents.progressText->setText(std::to_wstring(progress) + L"%");
		m_movementTools_descComponents.progressGroup->setVisibility(desc.hasAchievementProgressBar);

		m_movementTools_descComponents.lockedGroup->setVisibility(desc.isLocked);
		m_movementTools_descComponents.unlockedGroup->setVisibility(!desc.isLocked);
	}
}

void LobbyV2UIState::setVisibleMeleeTool(size_t index)
{
	if (index >= m_meleeToolDescriptions.size())
		return;
	if (m_meleeToolVisible != index) {
		m_meleeToolVisible = index;
		MeleeToolDescription desc = m_meleeToolDescriptions[index];
		m_meleeTools_descComponents.title->setText(desc.name);
		m_meleeTools_descComponents.description->setText(desc.description);
		m_meleeTools_descComponents.icon->load(str2wstr(desc.iconName));
		m_meleeTools_descComponents.unlockDescription->setText(desc.unlockDescription);

		int progress = getUnlockProgress_melee(desc.type);
		UIPosition progressBar = m_meleeTools_descComponents.progressBarFull->getUIPosition();
		UIPosition newProgress = UIPosition(
			float2(progressBar.getLeftEdge(), progressBar.getCenter().y),
			float2(Lerp(0.0f, progressBar.getSize().x, (float)progress / 100.f), progressBar.getSize().y),
			HorAlign::Left, VerAlign::Center
		);
		m_meleeTools_descComponents.progressBarFill->setUIPosition(newProgress);
		m_meleeTools_descComponents.progressText->setText(std::to_wstring(progress) + L"%");
		m_meleeTools_descComponents.progressGroup->setVisibility(desc.hasAchievementProgressBar);

		for (size_t i = 0; i < m_meleeTools_descComponents.damagePins.size(); i++)
		{
			int statIndex = (int)m_meleeTools_descComponents.damagePins.size() - (int)i;
			bool visible = (statIndex <= desc.damageStat);
			m_meleeTools_descComponents.damagePins[i]->setVisibility(visible);
		}
		for (size_t i = 0; i < m_meleeTools_descComponents.speedPins.size(); i++)
		{
			int statIndex = (int)m_meleeTools_descComponents.damagePins.size() - (int)i;
			bool visible = (statIndex <= desc.speedStat);
			m_meleeTools_descComponents.speedPins[i]->setVisibility(visible);
		}
		m_meleeTools_descComponents.lockedGroup->setVisibility(desc.isLocked);
		m_meleeTools_descComponents.unlockedGroup->setVisibility(!desc.isLocked);
	}
}

void LobbyV2UIState::setVisibleHat(size_t index)
{
	if (index >= m_hatDescriptions.size())
		return;
	if (m_hatsVisible != index) {
		m_hatsVisible = index;
		HatDescription desc = m_hatDescriptions[index];
		m_hats_descComponents.title->setText(desc.name);
		m_hats_descComponents.description->setText(desc.description);
		m_hats_descComponents.icon->load(str2wstr(desc.iconName));
		m_hats_descComponents.unlockDescription->setText(desc.unlockDescription);

		int progress = getUnlockProgress_hats(desc.type);
		UIPosition progressBar = m_hats_descComponents.progressBarFull->getUIPosition();
		UIPosition newProgress = UIPosition(
			float2(progressBar.getLeftEdge(), progressBar.getCenter().y),
			float2(Lerp(0.0f, progressBar.getSize().x, (float)progress / 100.f), progressBar.getSize().y),
			HorAlign::Left, VerAlign::Center
		);
		m_hats_descComponents.progressBarFill->setUIPosition(newProgress);
		m_hats_descComponents.progressText->setText(std::to_wstring(progress) + L"%");
		m_hats_descComponents.progressGroup->setVisibility(desc.hasAchievementProgressBar);

		m_hats_descComponents.lockedGroup->setVisibility(desc.isLocked);
		m_hats_descComponents.unlockedGroup->setVisibility(!desc.isLocked);
	}
}

LobbyV2UIState::LobbyV2UIState() : StateItem("LobbyV2UIState")
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backgroundTexture = TextureRepository::getInstance()->get("Background_Empty.jpg", false);

	m_toolSelectSound.setSound("toolSelect");

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>(UIPosition());
	m_groupMatchmakingWidget->setIsRootParent();

	if (Network::getInstance()->getLobbyManager().getType() == LobbyMatchType::Sandbox)
	{
		m_groupMatchmakingWidget->setInviteButtonVisibility(false);
	}

	// Setup tool descriptions
	{ // Damage
		{ // Dynamite
			DamageToolDescription desc;
			desc.type = ExplosionToolType::Dynamite;
			desc.name = Localization::getWString(L"ui.tools.dynamite");
			desc.iconName = "icon_dynamite.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.dynamite");
			desc.damageStat = 4;
			desc.statType = Localization::getWString(L"ui.tools.stats.explosive");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.arc");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.timer");
			m_damageToolDescriptions.push_back(desc);
		}
		{ // Rocket 
			DamageToolDescription desc;
			desc.type = ExplosionToolType::RocketLauncher;
			desc.name = Localization::getWString(L"ui.tools.rocket");
			desc.iconName = "icon_rocket.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.rocket");
			desc.damageStat = 3;
			desc.statType = Localization::getWString(L"ui.tools.stats.explosive");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.homing");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.impact");
			desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.unlock_rocket");
			desc.hasAchievementProgressBar = true;
			desc.unlockAchievement = StatsManager::Achievement::unlock_rocket;
			desc.isLocked = true;
			m_damageToolDescriptions.push_back(desc);
		}
		{ // Magnetic Bomb
			DamageToolDescription desc;
			desc.type = ExplosionToolType::MagneticBomb;
			desc.name = Localization::getWString(L"ui.tools.magnetic");
			desc.iconName = "icon_magnetic.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.magnetic");
			desc.damageStat = 1;
			desc.statType = Localization::getWString(L"ui.tools.stats.magnetic");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.arc");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.timer");
			desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.unlock_magnetic_bomb");
			desc.hasAchievementProgressBar = true;
			desc.unlockAchievement = StatsManager::Achievement::unlock_magnetic_bomb;
			desc.isLocked = true;
			m_damageToolDescriptions.push_back(desc);
		}
		{ // Detonable Bomb
			DamageToolDescription desc;
			desc.type = ExplosionToolType::DetonableSticky;
			desc.name = Localization::getWString(L"ui.tools.detonable");
			desc.iconName = "icon_detonable.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.detonable");
			desc.damageStat = 2;
			desc.statType = Localization::getWString(L"ui.tools.stats.explosive");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.arc");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.controlled");
			desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.unlock_detonable_bomb");
			desc.hasAchievementProgressBar = true;
			desc.unlockAchievement = StatsManager::Achievement::unlock_detonable_bomb;
			desc.isLocked = true;
			m_damageToolDescriptions.push_back(desc);
		}
	}
	{ // Movement
		{ // Grappling Hook
			MovementToolDescription desc;
			desc.type = MovementToolType::Grapple;
			desc.name = Localization::getWString(L"ui.tools.grapple");
			desc.iconName = "icon_grappling.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.grapple");
			m_movementToolDescriptions.push_back(desc);
		}
		{ // Jetpack 
			MovementToolDescription desc;
			desc.type = MovementToolType::Jetpack;
			desc.name = Localization::getWString(L"ui.tools.jetpack");
			desc.iconName = "icon_jetpack.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.jetpack");
			desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.unlock_jetpack");
			desc.hasAchievementProgressBar = false;
			desc.unlockAchievement = StatsManager::Achievement::unlock_jetpack;
			desc.isLocked = true;
			m_movementToolDescriptions.push_back(desc);
		}
	}
	{ // Melee
		{ // Pickaxe
			MeleeToolDescription desc;
			desc.type = MeleeToolType::Pickaxe;
			desc.name = Localization::getWString(L"ui.tools.pickaxe");
			desc.iconName = "icon_pickaxe.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.pickaxe");
			desc.damageStat = 3;
			desc.speedStat = 2;
			desc.specialDescription = "";
			m_meleeToolDescriptions.push_back(desc);
		}
		{ // Shovel
			MeleeToolDescription desc;
			desc.type = MeleeToolType::Shovel;
			desc.name = Localization::getWString(L"ui.tools.shovel");
			desc.iconName = "icon_shovel.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.shovel");
			desc.damageStat = 4;
			desc.speedStat = 1;
			desc.specialDescription = "";
			desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.unlock_shovel");
			desc.hasAchievementProgressBar = true;
			desc.unlockAchievement = StatsManager::Achievement::unlock_shovel;
			desc.isLocked = true;
			m_meleeToolDescriptions.push_back(desc);
		}
		{ // Drill
			MeleeToolDescription desc;
			desc.type = MeleeToolType::Drill;
			desc.name = Localization::getWString(L"ui.tools.drill");
			desc.iconName = "icon_drill.png";
			desc.description = Localization::getWString(L"ui.tools.descriptions.drill");
			desc.damageStat = 1;
			desc.speedStat = 4;
			desc.specialDescription = "";
			desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.unlock_drill");
			desc.hasAchievementProgressBar = true;
			desc.unlockAchievement = StatsManager::Achievement::unlock_drill;
			desc.isLocked = true;
			m_meleeToolDescriptions.push_back(desc);
		}
	}
	{ // Hats
		{ // Mining Helmet
			HatDescription desc;
			desc.type = HatType::MiningHelmet;
			desc.name = Localization::getWString(L"ui.hats.mininghelmet");
			desc.iconName = "icon_mininghelmet.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.mininghelmet");
			m_hatDescriptions.push_back(desc);
		}
		{ // Top Hat
			HatDescription desc;
			desc.type = HatType::TopHat;
			desc.name = Localization::getWString(L"ui.hats.tophat");
			desc.iconName = "icon_tophat.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.tophat");
			//desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.<TODO>");
			//desc.hasAchievementProgressBar = true;
			//desc.unlockAchievement = StatsManager::Achievement::<TODO>;
			//desc.isLocked = true;
			m_hatDescriptions.push_back(desc);
		}
		{ // Party Hat
			HatDescription desc;
			desc.type = HatType::PartyHat;
			desc.name = Localization::getWString(L"ui.hats.partyhat");
			desc.iconName = "icon_partyhat.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.partyhat");
			//desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.<TODO>");
			//desc.hasAchievementProgressBar = true;
			//desc.unlockAchievement = StatsManager::Achievement::<TODO>;
			//desc.isLocked = true;
			m_hatDescriptions.push_back(desc);
		}
		{ // Dunce Cap
			HatDescription desc;
			desc.type = HatType::DunceCap;
			desc.name = Localization::getWString(L"ui.hats.duncecap");
			desc.iconName = "icon_duncecap.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.duncecap");
			desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.suicide");
			desc.hasAchievementProgressBar = false;
			desc.unlockAchievement = StatsManager::Achievement::suicide;
			desc.isLocked = true;
			m_hatDescriptions.push_back(desc);
		}
		{ // Bowler Hat
			HatDescription desc;
			desc.type = HatType::BowlerHat;
			desc.name = Localization::getWString(L"ui.hats.bowler");
			desc.iconName = "icon_bowler.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.bowler");
			//desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.<TODO>");
			//desc.hasAchievementProgressBar = true;
			//desc.unlockAchievement = StatsManager::Achievement::<TODO>;
			//desc.isLocked = true;
			m_hatDescriptions.push_back(desc);
		}
		{ // Melon Cap
			HatDescription desc;
			desc.type = HatType::MelonCap;
			desc.name = Localization::getWString(L"ui.hats.meloncap");
			desc.iconName = "icon_meloncap.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.meloncap");
			//desc.unlockDescription = Localization::getWString(L"ui.achievements.descriptions.<TODO>");
			//desc.hasAchievementProgressBar = true;
			//desc.unlockAchievement = StatsManager::Achievement::<TODO>;
			//desc.isLocked = true;
			m_hatDescriptions.push_back(desc);
		}
		{ // Captain Hat
			HatDescription desc;
			desc.type = HatType::CaptainHat;
			desc.name = Localization::getWString(L"ui.hats.captainhat");
			desc.iconName = "icon_captainhat.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.captainhat");
			desc.hasAchievementProgressBar = false;
			desc.unlockApp = Apps::DreadlineNetQuota;
			m_hatDescriptions.push_back(desc);
		}
		{ // Sylvester Hat
			HatDescription desc;
			desc.type = HatType::SylvesterHat;
			desc.name = Localization::getWString(L"ui.hats.sylvesterhat");
			desc.iconName = "icon_sylvester.png";
			desc.description = Localization::getWString(L"ui.hats.descriptions.sylvesterhat");
			desc.hasAchievementProgressBar = false;
			desc.unlockApp = Apps::DreadlineNetQuota;
			m_hatDescriptions.push_back(desc);
		}
	}

	m_UIRoot = std::make_shared<UIGroup>();

	//Exit-pop-up
	m_exitPopup = std::make_unique<ConfirmationPopup>(Localization::getWString(L"ui.common.exit_prompt"), float2(500.f, 200.f));
	m_exitPopup->setIsRootParent(true);
	m_exitPopup->setVisibility(false);

	{ // Cam orbit hitbox
		// Note: translation is set in update
		m_UIRoot->addChild(m_characterPreview.getCameraOrbitHitbox());
	}

	{   // Player loadout
		float2 size(100.f, 100.f);

		{
			std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Bottom));
			background->setTranslation(float2((screenSize.x * 0.75) - m_playerLoadoutIconSize.x - m_playerLoadoutIconPadding, screenSize.y - m_playerLoadoutIconScreenOffset));
			background->setRoundness(10.f);
			background->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
			background->setDynamicScaling(true);
			background->setIsRootParent(true);

			m_playerLoadoutDamageIcon = std::make_shared<Image>(UIRect(background->getUIPosition().getRect()).inset(m_playerLoadoutIconInternalPadding), L"icon_dynamite.png");
			m_UIRoot->addChild(background);
			background->addChild(m_playerLoadoutDamageIcon);
		}

		{
			std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Bottom));
			background->setTranslation(float2((screenSize.x * 0.75), screenSize.y - m_playerLoadoutIconScreenOffset));
			background->setRoundness(10.f);
			background->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
			background->setDynamicScaling(true);
			background->setIsRootParent(true);

			m_playerLoadoutMovementIcon = std::make_shared<Image>(UIRect(background->getUIPosition().getRect()).inset(m_playerLoadoutIconInternalPadding), L"icon_grappling.png");
			m_UIRoot->addChild(background);
			background->addChild(m_playerLoadoutMovementIcon);
		}

		{
			std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Bottom));
			background->setTranslation(float2((screenSize.x * 0.75) + m_playerLoadoutIconSize.x + m_playerLoadoutIconPadding, screenSize.y - m_playerLoadoutIconScreenOffset));
			background->setRoundness(10.f);
			background->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
			background->setDynamicScaling(true);
			background->setIsRootParent(true);

			m_playerLoadoutMeleeIcon = std::make_shared<Image>(UIRect(background->getUIPosition().getRect()).inset(m_playerLoadoutIconInternalPadding), L"icon_pickaxe.png");

			m_UIRoot->addChild(background);
			background->addChild(m_playerLoadoutMeleeIcon);
		}
	}

	// Used to create new local scope parents
	auto fNewParentScope = [](std::shared_ptr<UIGroup>& previousParent) -> std::shared_ptr<UIGroup> {
		std::shared_ptr<UIGroup> group = std::make_shared<UIGroup>();
		previousParent->addChild(group);
		return group;
		};

	// Debug: Quick and dirty way of rendering a rect
	auto visualizeRect = [](std::shared_ptr<UIComponent> parent, D2D1_RECT_F rect, Color color) {
		std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(rect));
		parent->addChild(node);
		node->setSolidFillColor(color);
		};

	// Ready button
	{
		std::shared_ptr<UIGroup> parent = fNewParentScope(m_UIRoot);
		parent->setDynamicScaling(true);
		parent->setIsRootParent(true);
		parent->setTranslation(screenSize * float2(1920.f * 0.75f, 75.f) / float2(1920.f, 1080.f));
		{ // button
			float2 pos(0, 0);
			float2 size(170.f, 48.f);
			std::shared_ptr<UIButton> node = std::make_shared<UIButton>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
			node->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
			node->setEdgeRoundess(10.f);
			node->setShadowOffset(8.f);
			node->setText(
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				Localization::getWString(L"ui.lobby.ready"));
			node->setColor(Color(0xf79617, 1.f), Color(0xfb6b1d, 1.f), UIPalette::White);
			node->init();
			parent->addChild(node);
			m_UIReadyButton = node;
		}
		{ // Symbol
			float2 pos(-170.f / 2 - 15.f, 4);
			float2 size(40, 40);
			std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(pos, size, HorAlign::Right, VerAlign::Center), L"Xbox_A.svg");
			parent->addChild(node);
			m_UIReadyButtonSymbol = node;
		}
		{ // Countdown Text
			float2 pos(0, 48.f / 2 + 15.f);
			float2 size(100, 50);
			std::shared_ptr<Text> node = std::make_shared<Text>(
				UIPosition(pos, size, HorAlign::Center, VerAlign::Top),
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 50.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				L"X"
			);
			parent->addChild(node);
			m_UIReadyTextCountdown = node;
		}
	}

	// Color Picker
	{
		std::shared_ptr<UIGroup> parent = fNewParentScope(m_UIRoot);
		parent->setDynamicScaling(true);
		parent->setIsRootParent(true);
		parent->setTranslation(screenSize * float2(1920.f - 129.f - 60.f, 129.f + 60.f) / float2(1920.f, 1080.f));
		{ // Bounding Area
			float radius = 300.f;
			float2 pos(0, 0);
			float2 size(radius * 2, radius * 2);
			std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
			parent->addChild(node);
			node->setSolidFillColor(UIPalette::Transparent);
			//node->setSolidFillColor(Color(float3(1.f), 0.25f)); // DEBUG show hitbox
			m_colorPickerBoundingArea = node;
		}
		{ // minerals
			for (size_t i = 0; i < (int)ShapeLib::Mineral::ColorType::LENGTH; i++)
			{
				ColorPickerShard shard;

				float angle = (float)i / (float)ShapeLib::Mineral::ColorType::LENGTH * DirectX::XM_2PI;
				angle -= DirectX::XM_PIDIV2; // start at top, goes clockwise
				angle += (0.5f * DirectX::XM_2PI / (int)ShapeLib::Mineral::ColorType::LENGTH); // small offset in angle. Looks cooler.
				constexpr float partScale = 60.f;
				constexpr float radiusOffset = partScale / 3 + 54.f;
				// group
				std::shared_ptr<UIGroup> shardGroup = fNewParentScope(parent);
				shard.shardGroup = shardGroup;
				shardGroup->setTranslation(float2(cos(angle), sin(angle)) * radiusOffset);
				shardGroup->setRotation(RadianToDegree(angle + DirectX::XM_PIDIV2));
				{ // bounding box
					std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
					shardGroup->addChild(node);
					//node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, partScale));
					float v = 0.5f * DirectX::XM_2PI / (int)ShapeLib::Mineral::ColorType::LENGTH;
					node->createShape({
						float2(0, radiusOffset),
						float2(-sin(v) * (radiusOffset + 60.f), -60.f),
						float2(sin(v) * (radiusOffset + 60.f), -60.f),
						});
					//node->setSolidFillColor(Color(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB(), 0.5f)); // DEBUG show hitbox
					node->setSolidFillColor(UIPalette::Transparent);
					shard.boundingBox = node; // use for intersection tests
				}
				{ // shard visual
					// container
					std::shared_ptr<UIGroup> partGroup = fNewParentScope(shardGroup);
					shard.partGroup = partGroup;
					// parts
					{ // highlight
						float2 size = float2(250.f);
						D2D1_RECT_F rect = moveRect(D2D1::RectF(-size.x / 2, -size.y / 2, size.x / 2, size.y / 2), float2(0, 30.f));
						std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(UIPosition(rect));
						partGroup->addChild(node);
						float3 mixColor;
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB();
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left).getRGB();
						mixColor += ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right).getRGB();
						mixColor /= 3.f;
						std::vector<D2D1_GRADIENT_STOP> gradientVec;
						for (size_t i = 0; i < 10; i++) {
							float x = (float)i / 9;
							float attenuation = exp(-3.f * x) * (1.f - x);
							gradientVec.push_back(D2D1::GradientStop(x, D2D1::ColorF(mixColor.x, mixColor.y, mixColor.z, attenuation)));
						}
						node->getFillBrush().createRadialGradient(float2((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2), float2(0.7f * size.x / 2, size.y / 2), float2(0, 0), gradientVec);
						shard.highlight = node;
					}
					{ // Top
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top));
						shard.partTop = node;
					}
					{ // Right
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partRight, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right));
						shard.partRight = node;
					}
					{ // Left
						std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
						partGroup->addChild(node);
						node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partLeft, partScale));
						node->setSolidFillColor(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left));
						shard.partLeft = node;
					}
				}

				m_colorPickerShards.push_back(shard);
			}
		}
		// background
		{
			float radius = 54.f;
			float2 pos(0, 0);
			float2 size(radius * 2, radius * 2);
			std::shared_ptr<UIEllipse> node = std::make_shared<UIEllipse>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center));
			parent->addChild(node);
			node->setSolidFillColor(Color(0x2b212a, 1.0f));
		}
		// palette
		{
			float2 pos(0, 0);
			float2 size(72, 68);
			std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(pos, size, HorAlign::Center, VerAlign::Center), L"color_picker_palette.png");
			parent->addChild(node);
		}
		// sound
		{
			m_colorSelectSound.setSound("mineral_hit_1");
			m_colorSelectSound.setVolume(0.0f);
			m_colorSelectSound.setEffects(false);
		}
	}

	{ // lobby state
		std::shared_ptr<LobbyStateUI> lobbyStateUI = std::make_shared<LobbyStateUI>();
		lobbyStateUI->setDynamicScaling(true);
		lobbyStateUI->setIsRootParent(true);
		lobbyStateUI->setTranslation(screenSize* float2(600, 100) / float2(1920.f, 1080.f));
		m_UIRoot->addChild(lobbyStateUI);
		m_lobbyStateUI = lobbyStateUI;

		m_lobbyStateContentGroup = std::make_shared<UIGroup>();
		lobbyStateUI->addChild(m_lobbyStateContentGroup);

		setupLobbyStateUI();
	}
	{ // setup tabs
		std::shared_ptr<UIGroup> parent = fNewParentScope(m_UIRoot);
		parent->setDynamicScaling(true);
		parent->setIsRootParent(true);
		const float2 bodySize(1088, 520);
		parent->setTranslation(screenSize * float2(600, 1080 - bodySize.y - 150) / float2(1920.f, 1080.f));
		//parent->setTranslation(screenSize * float2(600, 1080 - bodySize.y - 75) / float2(1920.f, 1080.f));
		const float indent = 25.f;
		const D2D1_RECT_F bodyRect = D2D1::RectF(-bodySize.x / 2, 0, bodySize.x / 2, bodySize.y);
		{ // background
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			parent->addChild(node);
			node->setSolidFillColor(Color(0x2b212a, 0.5f));
			node->createShape({
				float2(bodySize.x / 2 - indent, 0),
				float2(bodySize.x / 2, indent),
				float2(bodySize.x / 2, bodySize.y - indent),
				float2(bodySize.x / 2 - indent, bodySize.y),
				float2(-bodySize.x / 2 + indent, bodySize.y),
				float2(-bodySize.x / 2, bodySize.y - indent),
				float2(-bodySize.x / 2, indent),
				float2(-bodySize.x / 2 + indent, 0),
				});
		}
		{ // background 1
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			parent->addChild(node);
			node->setSolidFillColor(Color(0x3e3546, 1.f));
			node->createShape({
				float2(bodySize.x / 2 - indent, 0),
				float2(bodySize.x / 2 - indent / 2, indent / 2),
				float2(-bodySize.x / 2 + indent / 2, indent / 2),
				float2(-bodySize.x / 2 + indent, 0),
				});
		}
		{ // background 2
			std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
			parent->addChild(node);
			node->getFillBrush().createLinearGradient(float2(-bodySize.x / 2, 0), float2(bodySize.x / 2, 0), {
				{0.0f, D2D1::ColorF(0x3e3546, 1.f)},
				{0.5f, D2D1::ColorF(0x251f25, 1.f)},
				{1.0f, D2D1::ColorF(0x3e3546, 1.f)},
				});
			node->createShape({
				float2(bodySize.x / 2 - indent / 2, bodySize.y - indent / 2),
				float2(bodySize.x / 2 - indent, bodySize.y),
				float2(-bodySize.x / 2 + indent, bodySize.y),
				float2(-bodySize.x / 2 + indent / 2, bodySize.y - indent / 2),
				});
		}
		{ // setup body
			{ // Settings tab
				std::shared_ptr<UIGroup> contentGroup = fNewParentScope(parent);
				contentGroup->setVisibility(false);
				m_setupTabContent[0] = contentGroup;
				UIRect contentRect = insetRect(bodyRect, indent);
				{ // scrollable content
					UIRect contentListRect = D2D1::RectF(contentRect.left, contentRect.top, contentRect.right - 37, contentRect.bottom);
					std::shared_ptr<ScrollableContentList> contentList = std::make_shared<ScrollableContentList>(UIPosition(contentListRect));
					contentGroup->addChild(contentList);
					const float itemHeight = 75.f;
					const float itemVerOffset = 10.f;
					const int numberOfItems = 13;
					contentList->setContentHeight(itemHeight * numberOfItems + itemVerOffset * (numberOfItems - 1));
					m_settingsTab_contentList = contentList;
					{ // items
						D2D1_RECT_F itemRect = D2D1::RectF(contentListRect.left, contentListRect.top, contentListRect.right, contentListRect.top + itemHeight);
						{ // Lock Settings
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.lock_settings"));
								itemGroup->addChild(node);
							}
							{ // element
								const float2 size(200.f, 45.f);
								std::shared_ptr<UIButton> node = std::make_shared<UIButton>(UIPosition(float2(itemRect.right - 25.f, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.common.locked"));
								node->setColor(UIPalette::V2::Blue, UIPalette::V2::DarkBlue);
								node->setEdgeRoundess(10.f);
								node->init();
								itemGroup->addChild(node);
								m_settingsTab.lockSettings = node;
							}
							{ // Greyout
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.5f));
								itemGroup->addChild(node);
								m_settingsTab.lockSettingsGreyout = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Teams
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.common.game_mode"));
								itemGroup->addChild(node);
							}
							{ // element
								const std::vector<std::wstring> gamemodesStr = {
								Localization::getWString(L"ui.lobby.ffa_4p"), Localization::getWString(L"ui.lobby.ffa_8p"), Localization::getWString(L"ui.lobby.teams_4v4"), Localization::getWString(L"ui.lobby.teams_2v2v2v2")
								};
								const float2 size(500.f, 50.f);
								std::shared_ptr<UIFlipSelector> node = std::make_shared<UIFlipSelector>(UIPosition(float2(itemRect.right - 25.f, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setSelections(gamemodesStr);
								itemGroup->addChild(node);
								m_settingsTab.gamemode = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Game Time
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.game_time"));
								itemGroup->addChild(node);
							}
							{ // element
								const float textPadding = 50.f;
								const float2 size(500.f - textPadding - 100.f, 50.f);
								std::shared_ptr<UISlider> node = std::make_shared<UISlider>(UIPosition(float2(itemRect.right - 25.f - textPadding, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setRange(1, 100);
								itemGroup->addChild(node);
								m_settingsTab.gameTime = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Point To Win
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.points_to_win"));
								itemGroup->addChild(node);
							}
							{ // element
								const float textPadding = 50.f;
								const float2 size(500.f - textPadding - 100.f, 50.f);
								std::shared_ptr<UISlider> node = std::make_shared<UISlider>(UIPosition(float2(itemRect.right - 25.f - textPadding, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setRange(1, 500);
								itemGroup->addChild(node);
								m_settingsTab.pointToWin = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Number of Carts
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.number_of_carts"));
								itemGroup->addChild(node);
							}
							{ // element
								const float textPadding = 50.f;
								const float2 size(500.f - textPadding - 100.f, 50.f);
								std::shared_ptr<UISlider> node = std::make_shared<UISlider>(UIPosition(float2(itemRect.right - 25.f - textPadding, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setRange(1, 8);
								itemGroup->addChild(node);
								m_settingsTab.numberOfCarts = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Point per cart
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.points_per_cart"));
								itemGroup->addChild(node);
							}
							{ // element
								const float textPadding = 50.f;
								const float2 size(500.f - textPadding - 100.f, 50.f);
								std::shared_ptr<UISlider> node = std::make_shared<UISlider>(UIPosition(float2(itemRect.right - 25.f - textPadding, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setRange(1, 100);
								itemGroup->addChild(node);
								m_settingsTab.pointsPerCart = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Cart respawn Time
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.cart_respawn_time"));
								itemGroup->addChild(node);
							}
							{ // element
								const float textPadding = 50.f;
								const float2 size(500.f - textPadding - 100.f, 50.f);
								std::shared_ptr<UISlider> node = std::make_shared<UISlider>(UIPosition(float2(itemRect.right - 25.f - textPadding, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setRange(1, 60);
								itemGroup->addChild(node);
								m_settingsTab.cartRespawnTime = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Larry Count
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.larry_count"));
								itemGroup->addChild(node);
							}
							{ // element
								const float textPadding = 50.f;
								const float2 size(500.f - textPadding - 100.f, 50.f);
								std::shared_ptr<UISlider> node = std::make_shared<UISlider>(UIPosition(float2(itemRect.right - 25.f - textPadding, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setRange(0, 10);
								itemGroup->addChild(node);
								m_settingsTab.larryCount = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Minerals
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.minerals"));
								itemGroup->addChild(node);
							}
							{ // element
								std::vector<std::wstring> options;
								for (const auto& option : m_lobbySettings_mineralDensityValues) {
									std::wstring lowercaseText = option.text;
									std::transform(lowercaseText.begin(), lowercaseText.end(), lowercaseText.begin(), [](wchar_t character) {
										return std::towlower(character);
									});
									std::wstring localizationKey = L"ui.common." + lowercaseText;
									options.push_back(Localization::getWString(localizationKey));
								}
								const float2 size(500.f, 50.f);
								std::shared_ptr<UIFlipSelector> node = std::make_shared<UIFlipSelector>(UIPosition(float2(itemRect.right - 25.f, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setSelections(options);
								itemGroup->addChild(node);
								m_settingsTab.minerals = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Map Size
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.map_size"));
								itemGroup->addChild(node);
							}
							{ // element
								std::vector<std::wstring> options;
								for (const auto& option : m_lobbySettings_mapSizeValues) {
									std::wstring lowercaseText = option.text;
									std::transform(lowercaseText.begin(), lowercaseText.end(), lowercaseText.begin(), [](wchar_t character) {
										return std::towlower(character);
									});
									std::wstring localizationKey = L"ui.common." + lowercaseText;
									options.push_back(Localization::getWString(localizationKey));
								}
								const float2 size(500.f, 50.f);
								std::shared_ptr<UIFlipSelector> node = std::make_shared<UIFlipSelector>(UIPosition(float2(itemRect.right - 25.f, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setSelections(options);
								itemGroup->addChild(node);
								m_settingsTab.mapSize = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Hotspots
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.hotspots"));
								itemGroup->addChild(node);
							}
							{ // element
								std::vector<std::wstring> options;
								for (const auto& option : m_lobbySettings_hotspotFrequencyValues) {
									std::wstring lowercaseText = option.text;
									std::transform(lowercaseText.begin(), lowercaseText.end(), lowercaseText.begin(), [](wchar_t character) {
										return std::towlower(character);
									});
									std::wstring localizationKey = L"ui.common." + lowercaseText;
									options.push_back(Localization::getWString(localizationKey));
								}
								const float2 size(500.f, 50.f);
								std::shared_ptr<UIFlipSelector> node = std::make_shared<UIFlipSelector>(UIPosition(float2(itemRect.right - 25.f, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setSelections(options);
								itemGroup->addChild(node);
								m_settingsTab.hotspots = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Powerups
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.lobby.powerups"));
								itemGroup->addChild(node);
							}
							{ // element
								std::vector<std::wstring> options;
								for (const auto& option : m_lobbySettings_powerupFrequencyValues) {
									std::wstring lowercaseText = option.text;
									std::transform(lowercaseText.begin(), lowercaseText.end(), lowercaseText.begin(), [](wchar_t character) {
										return std::towlower(character);
									});
									std::wstring localizationKey = L"ui.common." + lowercaseText;
									options.push_back(Localization::getWString(localizationKey));
								}
								const float2 size(500.f, 50.f);
								std::shared_ptr<UIFlipSelector> node = std::make_shared<UIFlipSelector>(UIPosition(float2(itemRect.right - 25.f, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setSelections(options);
								itemGroup->addChild(node);
								m_settingsTab.powerups = node;
							}
						}
						itemRect = moveRect(itemRect, float2(0.f, itemHeight + itemVerOffset));
						{ // Reset Button
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							contentList->addItem(itemGroup);
							{ // Background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								node->setRoundness(10.f);
								node->setSolidFillColor(UIPalette::V2::VeryDarkPurple);
								itemGroup->addChild(node);
							}
							{ // Text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(moveRect(itemRect, float2(20.f, 0.f))),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.common.reset"));
								itemGroup->addChild(node);
							}
							{ // element
								const float2 size(200.f, 45.f);
								std::shared_ptr<UIButton> node = std::make_shared<UIButton>(UIPosition(float2(itemRect.right - 25.f, (itemRect.top + itemRect.bottom) / 2), size, HorAlign::Right, VerAlign::Center));
								node->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), itemHeight * 0.4f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.common.reset"));
								node->setColor(UIPalette::V2::Red, UIPalette::V2::DarkRed);
								node->setEdgeRoundess(10.f);
								node->init();
								itemGroup->addChild(node);
								m_settingsTab.resetButton = node;
							}
						}
					}
				}
				{ // locked screen
					std::shared_ptr<UIGroup> lockedScreenGroup = std::make_shared<UIGroup>();
					contentGroup->addChild(lockedScreenGroup);
					m_settingsTab_lockedScreen = lockedScreenGroup;
					UIRect lockedScreenRect = UIRect(contentRect.left, contentRect.top, contentRect.right - 37.f, contentRect.bottom);
					{ // background
						UIRect rect = lockedScreenRect;
						std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(rect));
						node->setSolidFillColor(Color(UIPalette::Black.getRGB(), 0.5f));
						lockedScreenGroup->addChild(node);
					}
					// text
					const int itemsPerWidth = 5;
					const int itemsPerHeight = 6;
					for (size_t i = 0; i < itemsPerWidth * itemsPerHeight; i++)
					{
						float stepX = contentRect.width() / itemsPerWidth;
						float stepY = contentRect.height() / itemsPerHeight;
						float2 size(200.f, 35.f);
						float2 pos = float2((i % itemsPerWidth) * stepX, (i / itemsPerWidth) * stepY) + lockedScreenRect.edge(HorAlign::Left, VerAlign::Top) + float2(0.f, 20.f);
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(float2::Zero, size),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 35.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"LOCKED");
						node->setTranslation(pos + size / 2);
						node->setColor(Color(float3(0.3f), 0.5f));
						node->setRotation(-30.f);
						lockedScreenGroup->addChild(node);
					}
				}
			}
			{ // Damage Tab
				DamageToolDescComponents& descComponents = m_damageTools_descComponents;
				std::vector<ToolListComponents>& listComponents = m_damageTools_listComponents;
				std::shared_ptr<UIGroup> contentGroup = fNewParentScope(parent);
				std::shared_ptr<UIGroup> unlockedGroup = std::make_shared<UIGroup>();
				std::shared_ptr<UIGroup> lockedGroup = std::make_shared<UIGroup>();
				contentGroup->setVisibility(false);
				m_setupTabContent[1] = contentGroup;
				descComponents.unlockedGroup = unlockedGroup;
				descComponents.lockedGroup = lockedGroup;
				D2D1_RECT_F contentRect = insetRect(bodyRect, indent);
				D2D1_RECT_F toolInfoRect = insetRect(D2D1::RectF(contentRect.left, contentRect.top, contentRect.left + 300.f, contentRect.bottom), 5.f);
				D2D1_RECT_F toolDescRect = insetRect(D2D1::RectF(toolInfoRect.right + 15.f, contentRect.top, contentRect.right, contentRect.top + 180.f), 5.f);
				D2D1_RECT_F toolListRect = insetRect(D2D1::RectF(toolInfoRect.right + 15.f, toolDescRect.bottom, contentRect.right - 50.f, contentRect.bottom), 5.f);
				{ // tool info
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolInfoRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(UIPalette::White);
					}

					UIRect iconRect = insetRect(D2D1::RectF(toolInfoRect.left, toolInfoRect.top, toolInfoRect.right, toolInfoRect.top + (toolInfoRect.right - toolInfoRect.left)), 10.f);
					{ // background for icon
						std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(iconRect));
						contentGroup->addChild(node);
						node->setSolidFillColor(Color(0x2b212a, 1.f));
						node->setSolidOutline(UIPalette::V2::LightPurple, 15.f);
						node->setRoundness(15.f);
					}
					{ // icon
						std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(iconRect.inset(30)));
						contentGroup->addChild(node);
						descComponents.icon = node;
					}
					{ // lock icon
						UIRect greyoutRect = insetRect(D2D1::RectF(toolInfoRect.left, toolInfoRect.top, toolInfoRect.right, toolInfoRect.top + (toolInfoRect.right - toolInfoRect.left)), 17.5f);
						std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutRect));
						greyout->setRoundness(10.f);
						greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
						lockedGroup->addChild(greyout);

						std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(iconRect.inset(30)), L"Lobby_Lock.svg");
						lockedGroup->addChild(node);
					}
					{ // stats
						D2D1_RECT_F statsRect = insetRect(D2D1::RectF(toolInfoRect.left, iconRect.bottom + 5.f, toolInfoRect.right, toolInfoRect.bottom), 20.f);
						D2D1_RECT_F damageStatRect = D2D1::RectF(statsRect.left, statsRect.top, statsRect.right, statsRect.top + 25.f);
						D2D1_RECT_F typeStatRect = D2D1::RectF(statsRect.left, damageStatRect.bottom, statsRect.right, damageStatRect.bottom + 25.f + 5.f);
						D2D1_RECT_F movementStatRect = D2D1::RectF(statsRect.left, typeStatRect.bottom, statsRect.right, typeStatRect.bottom + 25.f + 5.f);
						D2D1_RECT_F detonationStatRect = D2D1::RectF(statsRect.left, movementStatRect.bottom, statsRect.right, movementStatRect.bottom + 25.f + 5.f);
						{ // damage stat
							{ // text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(damageStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.tools.stats.damage"));
								unlockedGroup->addChild(node);
								node->setColor(UIPalette::White);
							}
							{ // pins
								float pinScale = 20.f;
								for (size_t iPin = 0; iPin < 5; iPin++)
								{
									{ // background pin
										std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
										unlockedGroup->addChild(node);
										node->setTranslation(damageStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, damageStatRect.top);
										node->setSolidFillColor(Color(0x2b212a, 1.f));
										node->setSolidOutline(Color(0x7f708a, 1.f), 3.f);
										node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
									}
									{ // colored pin
										std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
										unlockedGroup->addChild(node);
										node->setTranslation(damageStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, damageStatRect.top);
										node->setSolidFillColor(Color(0xb22334, 1.f));
										node->setSolidOutline(Color(0xb22334, 1.f), 3.f);
										node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
										descComponents.damagePins[iPin] = node;
									}
								}
							}
						}
						{ // stat type
							{ // text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(typeStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.tools.stats.type"));
								unlockedGroup->addChild(node);
								node->setColor(UIPalette::White);
							}
							{ // value
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(typeStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									L"VALUE");
								unlockedGroup->addChild(node);
								node->setColor(Color(0xf79617, 1.f));
								descComponents.statType = node;
							}
						}
						{ // stat movement
							{ // text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(movementStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.tools.stats.movement"));
								unlockedGroup->addChild(node);
								node->setColor(UIPalette::White);
							}
							{ // value
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(movementStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									L"VALUE");
								unlockedGroup->addChild(node);
								node->setColor(Color(0xf79617, 1.f));
								descComponents.statMovement = node;
							}
						}
						{ // stat detonation
							{ // text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(detonationStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.tools.stats.detonation"));
								unlockedGroup->addChild(node);
								node->setColor(UIPalette::White);
							}
							{ // value
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(detonationStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									L"VALUE");
								unlockedGroup->addChild(node);
								node->setColor(Color(0xf79617, 1.f));
								descComponents.statDetonation = node;
							}
						}
						{ // special ability
							// TODO
						}
					}
				}
				{ // tool description
					//visualizeRect(contentGroup, toolListRect, UIPalette::CarrotOrange); // DEBUG
					D2D1_RECT_F rectToolHeader = D2D1::RectF(toolDescRect.left, toolDescRect.top, toolDescRect.right, toolDescRect.top + 50);
					D2D1_RECT_F rectToolDesc = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom, toolDescRect.right, toolDescRect.bottom);
					{ // tool name
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"TOOL NAME");
						unlockedGroup->addChild(node);
						node->setColor(Color(0xf79617, 1.f));
						descComponents.title = node;
					}
					{
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"???");
						node->setColor(Color(0xf79617, 1.f));
						lockedGroup->addChild(node);
					}
					{ // description
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolDesc),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Tool description");
						unlockedGroup->addChild(node);
						node->setColor(UIPalette::White);
						descComponents.description = node;
					}
					{ // unlock description
						D2D1_RECT_F unlockDescRect = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom, toolDescRect.right, rectToolHeader.bottom + 60);
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(unlockDescRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Unlock description");
						node->setColor(UIPalette::White);
						lockedGroup->addChild(node);
						descComponents.unlockDescription = node;
					}
					{ // progression bar
						D2D1_RECT_F progressionRect = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom + 75, toolDescRect.right - 10, toolDescRect.bottom);
						D2D1_RECT_F progressionFillRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.left - 5, progressionRect.bottom - 5);
						D2D1_RECT_F progressionFullRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.right - 5, progressionRect.bottom - 5);

						std::shared_ptr<UIGroup> progressGroup = std::make_shared<UIGroup>();
						lockedGroup->addChild(progressGroup);
						descComponents.progressGroup = progressGroup;

						std::shared_ptr<UIRectangle> progressBar = std::make_shared<UIRectangle>(UIPosition(progressionRect));
						progressBar->setRoundness(15.f);
						progressBar->setSolidOutline(UIPalette::V2::FlipSelectorBackgroundEdge, 10.f);
						progressBar->setSolidFillColor(UIPalette::V2::FlipSelectorBackground);
						progressGroup->addChild(progressBar);

						std::shared_ptr<UIRectangle> progressBarFill = std::make_shared<UIRectangle>(UIPosition(progressionFillRect));
						progressBarFill->setRoundness(10.f);
						progressBarFill->setSolidFillColor(UIPalette::V2::Green);
						progressGroup->addChild(progressBarFill);
						descComponents.progressBarFill = progressBarFill;

						std::shared_ptr<UIRectangle> progressBarFull = std::make_shared<UIRectangle>(UIPosition(progressionFullRect));
						progressBarFull->setRoundness(10.f);
						progressBarFull->setSolidFillColor(Color(0.0f, 0.0f, 0.0f, 0.0f));
						progressBarFull->setVisibility(false);
						progressGroup->addChild(progressBarFull);
						descComponents.progressBarFull = progressBarFull;

						std::shared_ptr<Text> progressText = std::make_shared<Text>(
							UIPosition(progressionRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"0%");
						progressGroup->addChild(progressText);
						descComponents.progressText = progressText;
					}
				}

				lockedGroup->setVisibility(false);
				contentGroup->addChild(unlockedGroup);
				contentGroup->addChild(lockedGroup);

				{ // tool picker
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolListRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(Color(0xF79617, 0.5));
					}

					std::shared_ptr<ScrollableContentList> toolList = std::make_shared<ScrollableContentList>(UIPosition(toolListRect));
					contentGroup->addChild(toolList);
					m_damageToolList = toolList;
					const size_t itemCap = 10;
					const size_t itemCount = m_damageToolDescriptions.size();
					const int itemsPerRow = 4;
					const float edgePadding = 20.f;
					const float itemPadding = 30.f;
					const float itemSize = ((toolListRect.right - toolListRect.left) - edgePadding * 2 - (itemsPerRow - 1) * itemPadding) / itemsPerRow;
					const D2D1_RECT_F itemRect = D2D1::RectF(0.f, 0.f, itemSize, itemSize);
					toolList->setContentHeight((itemSize + itemPadding) * ceil((float)itemCap / itemsPerRow) - itemPadding + edgePadding * 2);
					{ // items
						listComponents.resize(itemCount);
						for (size_t i = 0; i < itemCap; i++)
						{
							DamageToolDescription desc;
							if (i < itemCount)
								desc = m_damageToolDescriptions[i];
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							itemGroup->setUIPosition(UIPosition(itemRect)); // list need a rect to position items correctly
							itemGroup->setTranslation(
								toolListRect.left + edgePadding + float(i % itemsPerRow) * (itemSize + itemPadding),
								toolListRect.top + edgePadding + float(i / itemsPerRow) * (itemSize + itemPadding));
							toolList->addItem(itemGroup);
							{ // bounding area
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(insetRect(itemRect, -itemPadding / 2)));
								itemGroup->addChild(node);
								node->setSolidFillColor(UIPalette::Transparent);
								if (i < itemCount)
									listComponents[i].boundingArea = node;
							}
							{ // background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								itemGroup->addChild(node);
								node->setSolidFillColor(Color(0x2b212a, 1.f));
								node->setSolidOutline(Color(0x3e3546, 1.f), 15.f);
								node->setRoundness(10.f);
								if (i < itemCount)
									listComponents[i].highlight = node;
							}
							{ // icon
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center));
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								node->load(str2wstr(desc.iconName));
								if (i < itemCount)
									listComponents[i].icon = node;
							}
							{ // lock icon
								const float padding = 7.5f;
								const D2D1_RECT_F greyoutSize = D2D1::RectF(padding, padding, itemSize - padding, itemSize - padding);
								std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutSize));
								itemGroup->addChild(greyout);
								greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
								if (i < itemCount)
									listComponents[i].greyout = greyout;

								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center), L"Lobby_Lock.svg");
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].lockIcon = node;

								greyout->setVisibility(desc.isLocked);
								node->setVisibility(desc.isLocked);
							}
							{ // Xbox Y select icon
								float2 size(45, 45);
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), size), L"Xbox_Y_Normal.svg");
								node->setTranslation(float2(iconRect.left, iconRect.top));
								node->setVisibility(false);
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].controlerSelectIcon = node;
							}
						}
					}
				}
			}
			{ // Movement Tab
				MovementToolDescComponents& descComponents = m_movementTools_descComponents;
				std::vector<ToolListComponents>& listComponents = m_movementTools_listComponents;
				std::shared_ptr<UIGroup> contentGroup = fNewParentScope(parent);
				std::shared_ptr<UIGroup> unlockedGroup = std::make_shared<UIGroup>();
				std::shared_ptr<UIGroup> lockedGroup = std::make_shared<UIGroup>();
				contentGroup->setVisibility(false);
				m_setupTabContent[2] = contentGroup;
				descComponents.unlockedGroup = unlockedGroup;
				descComponents.lockedGroup = lockedGroup;
				D2D1_RECT_F contentRect = insetRect(bodyRect, indent);
				D2D1_RECT_F toolInfoRect = insetRect(D2D1::RectF(contentRect.left, contentRect.top, contentRect.left + 300.f, contentRect.bottom), 5.f);
				D2D1_RECT_F toolDescRect = insetRect(D2D1::RectF(toolInfoRect.right + 15.f, contentRect.top, contentRect.right, contentRect.top + 180.f), 5.f);
				D2D1_RECT_F toolListRect = insetRect(D2D1::RectF(toolInfoRect.right + 15.f, toolDescRect.bottom, contentRect.right - 50.f, contentRect.bottom), 5.f);
				{ // tool info
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolInfoRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(UIPalette::White);
					}

					UIRect iconRect = insetRect(D2D1::RectF(toolInfoRect.left, toolInfoRect.top, toolInfoRect.right, toolInfoRect.top + (toolInfoRect.right - toolInfoRect.left)), 10.f);
					{ // background for icon
						std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(iconRect));
						contentGroup->addChild(node);
						node->setSolidFillColor(Color(0x2b212a, 1.f));
						node->setSolidOutline(UIPalette::V2::LightPurple, 15.f);
						node->setRoundness(15.f);
					}
					{ // icon
						std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(insetRect(iconRect, 30.f)));
						contentGroup->addChild(node);
						m_movementTools_descComponents.icon = node;
					}
					{ // lock icon
						UIRect greyoutRect = insetRect(D2D1::RectF(toolInfoRect.left, toolInfoRect.top, toolInfoRect.right, toolInfoRect.top + (toolInfoRect.right - toolInfoRect.left)), 17.5f);
						std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutRect));
						greyout->setRoundness(10.f);
						greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
						lockedGroup->addChild(greyout);

						std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(iconRect.inset(30)), L"Lobby_Lock.svg");
						lockedGroup->addChild(node);
					}
					{ // stats
						D2D1_RECT_F statsRect = insetRect(D2D1::RectF(toolInfoRect.left, iconRect.bottom + 5.f, toolInfoRect.right, toolInfoRect.bottom), 20.f);
						// stats ??
					}
				}
				{ // tool description
					//visualizeRect(contentGroup, toolListRect, UIPalette::CarrotOrange); // DEBUG
					D2D1_RECT_F rectToolHeader = D2D1::RectF(toolDescRect.left, toolDescRect.top, toolDescRect.right, toolDescRect.top + 50);
					D2D1_RECT_F rectToolDesc = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom, toolDescRect.right, toolDescRect.bottom);
					{ // tool name
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"TOOL NAME");
						unlockedGroup->addChild(node);
						node->setColor(Color(0xf79617, 1.f));
						descComponents.title = node;
					}
					{
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"???");
						node->setColor(Color(0xf79617, 1.f));
						lockedGroup->addChild(node);
					}
					{ // description
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolDesc),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Tool description");
						unlockedGroup->addChild(node);
						node->setColor(UIPalette::White);
						descComponents.description = node;
					}
					{ // unlock description
						D2D1_RECT_F unlockDescRect = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom, toolDescRect.right, rectToolHeader.bottom + 60);
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(unlockDescRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Unlock description");
						node->setColor(UIPalette::White);
						lockedGroup->addChild(node);
						descComponents.unlockDescription = node;
					}
					{ // progression bar
						D2D1_RECT_F progressionRect = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom + 75, toolDescRect.right - 10, toolDescRect.bottom);
						D2D1_RECT_F progressionFillRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.left - 5, progressionRect.bottom - 5);
						D2D1_RECT_F progressionFullRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.right - 5, progressionRect.bottom - 5);

						std::shared_ptr<UIGroup> progressGroup = std::make_shared<UIGroup>();
						lockedGroup->addChild(progressGroup);
						descComponents.progressGroup = progressGroup;

						std::shared_ptr<UIRectangle> progressBar = std::make_shared<UIRectangle>(UIPosition(progressionRect));
						progressBar->setRoundness(15.f);
						progressBar->setSolidOutline(UIPalette::V2::FlipSelectorBackgroundEdge, 10.f);
						progressBar->setSolidFillColor(UIPalette::V2::FlipSelectorBackground);
						progressGroup->addChild(progressBar);

						std::shared_ptr<UIRectangle> progressBarFill = std::make_shared<UIRectangle>(UIPosition(progressionFillRect));
						progressBarFill->setRoundness(10.f);
						progressBarFill->setSolidFillColor(UIPalette::V2::Green);
						progressGroup->addChild(progressBarFill);
						descComponents.progressBarFill = progressBarFill;

						std::shared_ptr<UIRectangle> progressBarFull = std::make_shared<UIRectangle>(UIPosition(progressionFullRect));
						progressBarFull->setRoundness(10.f);
						progressBarFull->setSolidFillColor(Color(0.0f, 0.0f, 0.0f, 0.0f));
						progressBarFull->setVisibility(false);
						progressGroup->addChild(progressBarFull);
						descComponents.progressBarFull = progressBarFull;

						std::shared_ptr<Text> progressText = std::make_shared<Text>(
							UIPosition(progressionRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"0%");
						progressGroup->addChild(progressText);
						descComponents.progressText = progressText;
					}
				}
				lockedGroup->setVisibility(false);
				contentGroup->addChild(unlockedGroup);
				contentGroup->addChild(lockedGroup);
				{ // tool picker
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolListRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(UIPalette::Black);
					}

					std::shared_ptr<ScrollableContentList> toolList = std::make_shared<ScrollableContentList>(UIPosition(toolListRect));
					contentGroup->addChild(toolList);
					m_movementToolList = toolList;
					const size_t itemCap = 10;
					const size_t itemCount = m_movementToolDescriptions.size();
					const int itemsPerRow = 4;
					const float edgePadding = 20.f;
					const float itemPadding = 30.f;
					const float itemSize = ((toolListRect.right - toolListRect.left) - edgePadding * 2 - (itemsPerRow - 1) * itemPadding) / itemsPerRow;
					const D2D1_RECT_F itemRect = D2D1::RectF(0.f, 0.f, itemSize, itemSize);
					toolList->setContentHeight((itemSize + itemPadding) * ceil((float)itemCap / itemsPerRow) - itemPadding + edgePadding * 2);
					{ // items
						m_movementTools_listComponents.resize(itemCount);
						for (size_t i = 0; i < itemCap; i++)
						{
							MovementToolDescription desc;
							if (i < itemCount)
								desc = m_movementToolDescriptions[i];
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							itemGroup->setUIPosition(UIPosition(itemRect)); // list need a rect to position items correctly
							itemGroup->setTranslation(
								toolListRect.left + edgePadding + float(i % itemsPerRow) * (itemSize + itemPadding),
								toolListRect.top + edgePadding + float(i / itemsPerRow) * (itemSize + itemPadding));
							toolList->addItem(itemGroup);
							{ // bounding area
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(insetRect(itemRect, -itemPadding / 2)));
								itemGroup->addChild(node);
								node->setSolidFillColor(UIPalette::Transparent);
								if (i < itemCount)
									m_movementTools_listComponents[i].boundingArea = node;
							}
							{ // background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								itemGroup->addChild(node);
								node->setSolidFillColor(Color(0x2b212a, 1.f));
								node->setSolidOutline(Color(0x3e3546, 1.f), 15.f);
								node->setRoundness(10.f);
								if (i < itemCount)
									m_movementTools_listComponents[i].highlight = node;
							}
							{ // icon
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center));
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								node->load(str2wstr(desc.iconName));
								if (i < itemCount)
									m_movementTools_listComponents[i].icon = node;
							}
							{ // lock icon
								const float padding = 7.5f;
								const D2D1_RECT_F greyoutSize = D2D1::RectF(padding, padding, itemSize - padding, itemSize - padding);
								std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutSize));
								itemGroup->addChild(greyout);
								greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
								if (i < itemCount)
									listComponents[i].greyout = greyout;

								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center), L"Lobby_Lock.svg");
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].lockIcon = node;

								greyout->setVisibility(desc.isLocked);
								node->setVisibility(desc.isLocked);
							}
							{ // Xbox Y select icon
								float2 size(45, 45);
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), size), L"Xbox_Y_Normal.svg");
								node->setTranslation(float2(iconRect.left, iconRect.top));
								node->setVisibility(false);
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].controlerSelectIcon = node;
							}
						}
					}
				}
			}
			{ // Melee Tab
				MeleeToolDescComponents& descComponents = m_meleeTools_descComponents;
				std::vector<ToolListComponents>& listComponents = m_meleeTools_listComponents;
				std::shared_ptr<UIGroup> contentGroup = fNewParentScope(parent);
				std::shared_ptr<UIGroup> unlockedGroup = std::make_shared<UIGroup>();
				std::shared_ptr<UIGroup> lockedGroup = std::make_shared<UIGroup>();
				contentGroup->setVisibility(false);
				m_setupTabContent[3] = contentGroup;
				descComponents.unlockedGroup = unlockedGroup;
				descComponents.lockedGroup = lockedGroup;
				D2D1_RECT_F contentRect = insetRect(bodyRect, indent);
				D2D1_RECT_F toolInfoRect = insetRect(D2D1::RectF(contentRect.left, contentRect.top, contentRect.left + 300.f, contentRect.bottom), 5.f);
				D2D1_RECT_F toolDescRect = insetRect(D2D1::RectF(toolInfoRect.right + 15.f, contentRect.top, contentRect.right, contentRect.top + 180.f), 5.f);
				D2D1_RECT_F toolListRect = insetRect(D2D1::RectF(toolInfoRect.right + 15.f, toolDescRect.bottom, contentRect.right - 50.f, contentRect.bottom), 5.f);
				{ // tool info
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolInfoRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(UIPalette::White);
					}

					UIRect iconRect = insetRect(D2D1::RectF(toolInfoRect.left, toolInfoRect.top, toolInfoRect.right, toolInfoRect.top + (toolInfoRect.right - toolInfoRect.left)), 10.f);
					{ // background for icon
						std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(iconRect));
						contentGroup->addChild(node);
						node->setSolidFillColor(Color(0x2b212a, 1.f));
						node->setSolidOutline(UIPalette::V2::LightPurple, 15.f);
						node->setRoundness(15.f);
					}
					{ // icon
						std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(insetRect(iconRect, 30.f)));
						contentGroup->addChild(node);
						m_meleeTools_descComponents.icon = node;
					}
					{ // lock icon
						UIRect greyoutRect = insetRect(D2D1::RectF(toolInfoRect.left, toolInfoRect.top, toolInfoRect.right, toolInfoRect.top + (toolInfoRect.right - toolInfoRect.left)), 17.5f);
						std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutRect));
						greyout->setRoundness(10.f);
						greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
						lockedGroup->addChild(greyout);

						std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(iconRect.inset(30)), L"Lobby_Lock.svg");
						lockedGroup->addChild(node);
					}
					{ // stats
						D2D1_RECT_F statsRect = insetRect(D2D1::RectF(toolInfoRect.left, iconRect.bottom + 5.f, toolInfoRect.right, toolInfoRect.bottom), 20.f);
						D2D1_RECT_F damageStatRect = D2D1::RectF(statsRect.left, statsRect.top, statsRect.right, statsRect.top + 25.f);
						D2D1_RECT_F speedStatRect = moveRect(damageStatRect, float2(0, 25.f + 5.f));
						{ // damage stat
							{ // text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(damageStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.tools.stats.damage"));
								unlockedGroup->addChild(node);
								node->setColor(UIPalette::White);
							}
							{ // pins
								float pinScale = 20.f;
								for (size_t iPin = 0; iPin < 5; iPin++)
								{
									{ // background pin
										std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
										unlockedGroup->addChild(node);
										node->setTranslation(damageStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, damageStatRect.top);
										node->setSolidFillColor(Color(0x2b212a, 1.f));
										node->setSolidOutline(Color(0x7f708a, 1.f), 3.f);
										node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
									}
									{ // colored pin
										std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
										unlockedGroup->addChild(node);
										node->setTranslation(damageStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, damageStatRect.top);
										node->setSolidFillColor(Color(0xb22334, 1.f));
										node->setSolidOutline(Color(0xb22334, 1.f), 3.f);
										node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
										m_meleeTools_descComponents.damagePins[iPin] = node;
									}
								}
							}
						}
						{ // speed stat
							{ // text
								std::shared_ptr<Text> node = std::make_shared<Text>(
									UIPosition(speedStatRect),
									UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
									Localization::getWString(L"ui.tools.stats.movement"));
								unlockedGroup->addChild(node);
								node->setColor(UIPalette::White);
							}
							{ // pins
								float pinScale = 20.f;
								for (size_t iPin = 0; iPin < 5; iPin++)
								{
									{ // background pin
										std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
										unlockedGroup->addChild(node);
										node->setTranslation(speedStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, speedStatRect.top);
										node->setSolidFillColor(Color(0x2b212a, 1.f));
										node->setSolidOutline(Color(0x7f708a, 1.f), 3.f);
										node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
									}
									{ // colored pin
										std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
										unlockedGroup->addChild(node);
										node->setTranslation(speedStatRect.right - (0.5f + iPin) * 0.78f * pinScale - 5.f * iPin, speedStatRect.top);
										node->setSolidFillColor(Color(0xf79617, 1.f));
										node->setSolidOutline(Color(0xf79617, 1.f), 3.f);
										node->createShape(ShapeLib::Mineral::scaleShape(ShapeLib::Mineral::partFull, pinScale));
										m_meleeTools_descComponents.speedPins[iPin] = node;
									}
								}
							}
						}
						{ // special ability
							// TODO
						}
					}
				}
				{ // tool description
					//visualizeRect(contentGroup, toolListRect, UIPalette::CarrotOrange); // DEBUG
					D2D1_RECT_F rectToolHeader = D2D1::RectF(toolDescRect.left, toolDescRect.top, toolDescRect.right, toolDescRect.top + 50);
					D2D1_RECT_F rectToolDesc = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom, toolDescRect.right, toolDescRect.bottom);
					{ // tool name
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"TOOL NAME");
						unlockedGroup->addChild(node);
						node->setColor(Color(0xf79617, 1.f));
						descComponents.title = node;
					}
					{
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"???");
						node->setColor(Color(0xf79617, 1.f));
						lockedGroup->addChild(node);
					}
					{ // description
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectToolDesc),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Tool description");
						unlockedGroup->addChild(node);
						node->setColor(UIPalette::White);
						descComponents.description = node;
					}
					{ // unlock description
						D2D1_RECT_F unlockDescRect = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom, toolDescRect.right, rectToolHeader.bottom + 60);
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(unlockDescRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Unlock description");
						node->setColor(UIPalette::White);
						lockedGroup->addChild(node);
						descComponents.unlockDescription = node;
					}
					{ // progression bar
						D2D1_RECT_F progressionRect = D2D1::RectF(toolDescRect.left, rectToolHeader.bottom + 75, toolDescRect.right - 10, toolDescRect.bottom);
						D2D1_RECT_F progressionFillRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.left - 5, progressionRect.bottom - 5);
						D2D1_RECT_F progressionFullRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.right - 5, progressionRect.bottom - 5);

						std::shared_ptr<UIGroup> progressGroup = std::make_shared<UIGroup>();
						lockedGroup->addChild(progressGroup);
						descComponents.progressGroup = progressGroup;

						std::shared_ptr<UIRectangle> progressBar = std::make_shared<UIRectangle>(UIPosition(progressionRect));
						progressBar->setRoundness(15.f);
						progressBar->setSolidOutline(UIPalette::V2::FlipSelectorBackgroundEdge, 10.f);
						progressBar->setSolidFillColor(UIPalette::V2::FlipSelectorBackground);
						progressGroup->addChild(progressBar);

						std::shared_ptr<UIRectangle> progressBarFill = std::make_shared<UIRectangle>(UIPosition(progressionFillRect));
						progressBarFill->setRoundness(10.f);
						progressBarFill->setSolidFillColor(UIPalette::V2::Green);
						progressGroup->addChild(progressBarFill);
						descComponents.progressBarFill = progressBarFill;

						std::shared_ptr<UIRectangle> progressBarFull = std::make_shared<UIRectangle>(UIPosition(progressionFullRect));
						progressBarFull->setRoundness(10.f);
						progressBarFull->setSolidFillColor(Color(0.0f, 0.0f, 0.0f, 0.0f));
						progressBarFull->setVisibility(false);
						progressGroup->addChild(progressBarFull);
						descComponents.progressBarFull = progressBarFull;

						std::shared_ptr<Text> progressText = std::make_shared<Text>(
							UIPosition(progressionRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"0%");
						progressGroup->addChild(progressText);
						descComponents.progressText = progressText;
					}
				}
				lockedGroup->setVisibility(false);
				contentGroup->addChild(unlockedGroup);
				contentGroup->addChild(lockedGroup);
				{ // tool picker
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolListRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(UIPalette::Black);
					}

					std::shared_ptr<ScrollableContentList> toolList = std::make_shared<ScrollableContentList>(UIPosition(toolListRect));
					contentGroup->addChild(toolList);
					m_meleeToolList = toolList;
					const size_t itemCap = 10;
					const size_t itemCount = m_meleeToolDescriptions.size();
					const int itemsPerRow = 4;
					const float edgePadding = 20.f;
					const float itemPadding = 30.f;
					const float itemSize = ((toolListRect.right - toolListRect.left) - edgePadding * 2 - (itemsPerRow - 1) * itemPadding) / itemsPerRow;
					const D2D1_RECT_F itemRect = D2D1::RectF(0.f, 0.f, itemSize, itemSize);
					toolList->setContentHeight((itemSize + itemPadding) * ceil((float)itemCap / itemsPerRow) - itemPadding + edgePadding * 2);
					{ // items
						m_meleeTools_listComponents.resize(itemCount);
						for (size_t i = 0; i < itemCap; i++)
						{
							MeleeToolDescription desc;
							if (i < itemCount)
								desc = m_meleeToolDescriptions[i];
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							itemGroup->setUIPosition(UIPosition(itemRect)); // list need a rect to position items correctly
							itemGroup->setTranslation(
								toolListRect.left + edgePadding + float(i % itemsPerRow) * (itemSize + itemPadding),
								toolListRect.top + edgePadding + float(i / itemsPerRow) * (itemSize + itemPadding));
							toolList->addItem(itemGroup);
							{ // bounding area
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(insetRect(itemRect, -itemPadding / 2)));
								itemGroup->addChild(node);
								node->setSolidFillColor(UIPalette::Transparent);
								if (i < itemCount)
									m_meleeTools_listComponents[i].boundingArea = node;
							}
							{ // background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								itemGroup->addChild(node);
								node->setSolidFillColor(Color(0x2b212a, 1.f));
								node->setSolidOutline(Color(0x3e3546, 1.f), 15.f);
								node->setRoundness(10.f);
								if (i < itemCount)
									m_meleeTools_listComponents[i].highlight = node;
							}
							{ // icon
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center));
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								node->load(str2wstr(desc.iconName));
								if (i < itemCount)
									m_meleeTools_listComponents[i].icon = node;
							}
							{ // lock icon
								const float padding = 7.5f;
								const D2D1_RECT_F greyoutSize = D2D1::RectF(padding, padding, itemSize - padding, itemSize - padding);
								std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutSize));
								itemGroup->addChild(greyout);
								greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
								if (i < itemCount)
									listComponents[i].greyout = greyout;

								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center), L"Lobby_Lock.svg");
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].lockIcon = node;

								greyout->setVisibility(desc.isLocked);
								node->setVisibility(desc.isLocked);
							}
							{ // Xbox Y select icon
								float2 size(45, 45);
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), size), L"Xbox_Y_Normal.svg");
								node->setTranslation(float2(iconRect.left, iconRect.top));
								node->setVisibility(false);
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].controlerSelectIcon = node;
							}
						}
					}
				}
			}
			{ // Hats Tab
				HatDescComponents& descComponents = m_hats_descComponents;
				std::vector<ToolListComponents>& listComponents = m_hat_listComponents;
				std::shared_ptr<UIGroup> contentGroup = fNewParentScope(parent);
				std::shared_ptr<UIGroup> unlockedGroup = std::make_shared<UIGroup>();
				std::shared_ptr<UIGroup> lockedGroup = std::make_shared<UIGroup>();
				contentGroup->setVisibility(false);
				m_setupTabContent[4] = contentGroup;
				descComponents.unlockedGroup = unlockedGroup;
				descComponents.lockedGroup = lockedGroup;
				D2D1_RECT_F contentRect = insetRect(bodyRect, indent);
				D2D1_RECT_F hatInfoRect = insetRect(D2D1::RectF(contentRect.left, contentRect.top, contentRect.left + 300.f, contentRect.bottom), 5.f);
				D2D1_RECT_F hatDescRect = insetRect(D2D1::RectF(hatInfoRect.right + 15.f, contentRect.top, contentRect.right, contentRect.top + 180.f), 5.f);
				D2D1_RECT_F hatListRect = insetRect(D2D1::RectF(hatInfoRect.right + 15.f, hatDescRect.bottom, contentRect.right - 50.f, contentRect.bottom), 5.f);
				{ // tool info
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolInfoRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(UIPalette::White);
					}

					UIRect iconRect = insetRect(D2D1::RectF(hatInfoRect.left, hatInfoRect.top, hatInfoRect.right, hatInfoRect.top + (hatInfoRect.right - hatInfoRect.left)), 10.f);
					{ // background for icon
						std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(iconRect));
						contentGroup->addChild(node);
						node->setSolidFillColor(Color(0x2b212a, 1.f));
						node->setSolidOutline(UIPalette::V2::LightPurple, 15.f);
						node->setRoundness(15.f);
					}
					{ // icon
						std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(insetRect(iconRect, 30.f)));
						contentGroup->addChild(node);
						m_hats_descComponents.icon = node;
					}
					{ // lock icon
						UIRect greyoutRect = insetRect(D2D1::RectF(hatInfoRect.left, hatInfoRect.top, hatInfoRect.right, hatInfoRect.top + (hatInfoRect.right - hatInfoRect.left)), 17.5f);
						std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutRect));
						greyout->setRoundness(10.f);
						greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
						lockedGroup->addChild(greyout);

						std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(iconRect.inset(30)), L"Lobby_Lock.svg");
						lockedGroup->addChild(node);
					}
				}
				{ // tool description
					//visualizeRect(contentGroup, toolListRect, UIPalette::CarrotOrange); // DEBUG
					D2D1_RECT_F rectHatHeader = D2D1::RectF(hatDescRect.left, hatDescRect.top, hatDescRect.right, hatDescRect.top + 50);
					D2D1_RECT_F rectHatDesc = D2D1::RectF(hatDescRect.left, rectHatHeader.bottom, hatDescRect.right, hatDescRect.bottom);
					{ // tool name
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectHatHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"HAT NAME");
						unlockedGroup->addChild(node);
						node->setColor(Color(0xf79617, 1.f));
						descComponents.title = node;
					}
					{
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectHatHeader),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 40.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"???");
						node->setColor(Color(0xf79617, 1.f));
						lockedGroup->addChild(node);
					}
					{ // description
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(rectHatDesc),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Hat description");
						unlockedGroup->addChild(node);
						node->setColor(UIPalette::White);
						descComponents.description = node;
					}
					{ // unlock description
						D2D1_RECT_F unlockDescRect = D2D1::RectF(hatDescRect.left, rectHatHeader.bottom, hatDescRect.right, rectHatHeader.bottom + 60);
						std::shared_ptr<Text> node = std::make_shared<Text>(
							UIPosition(unlockDescRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
							L"Unlock description");
						node->setColor(UIPalette::White);
						lockedGroup->addChild(node);
						descComponents.unlockDescription = node;
					}
					{ // progression bar
						D2D1_RECT_F progressionRect = D2D1::RectF(hatDescRect.left, rectHatHeader.bottom + 75, hatDescRect.right - 10, hatDescRect.bottom);
						D2D1_RECT_F progressionFillRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.left - 5, progressionRect.bottom - 5);
						D2D1_RECT_F progressionFullRect = D2D1::RectF(progressionRect.left + 5, progressionRect.top + 5, progressionRect.right - 5, progressionRect.bottom - 5);

						std::shared_ptr<UIGroup> progressGroup = std::make_shared<UIGroup>();
						lockedGroup->addChild(progressGroup);
						descComponents.progressGroup = progressGroup;

						std::shared_ptr<UIRectangle> progressBar = std::make_shared<UIRectangle>(UIPosition(progressionRect));
						progressBar->setRoundness(15.f);
						progressBar->setSolidOutline(UIPalette::V2::FlipSelectorBackgroundEdge, 10.f);
						progressBar->setSolidFillColor(UIPalette::V2::FlipSelectorBackground);
						progressGroup->addChild(progressBar);

						std::shared_ptr<UIRectangle> progressBarFill = std::make_shared<UIRectangle>(UIPosition(progressionFillRect));
						progressBarFill->setRoundness(10.f);
						progressBarFill->setSolidFillColor(UIPalette::V2::Green);
						progressGroup->addChild(progressBarFill);
						descComponents.progressBarFill = progressBarFill;

						std::shared_ptr<UIRectangle> progressBarFull = std::make_shared<UIRectangle>(UIPosition(progressionFullRect));
						progressBarFull->setRoundness(10.f);
						progressBarFull->setSolidFillColor(Color(0.0f, 0.0f, 0.0f, 0.0f));
						progressBarFull->setVisibility(false);
						progressGroup->addChild(progressBarFull);
						descComponents.progressBarFull = progressBarFull;

						std::shared_ptr<Text> progressText = std::make_shared<Text>(
							UIPosition(progressionRect),
							UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
							L"0%");
						progressGroup->addChild(progressText);
						descComponents.progressText = progressText;
					}
				}
				lockedGroup->setVisibility(false);
				contentGroup->addChild(unlockedGroup);
				contentGroup->addChild(lockedGroup);
				{ // hat picker
					{ // DEBUG rect
						//std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(toolListRect));
						//contentGroup->addChild(node);
						//node->setSolidFillColor(UIPalette::Black);
					}

					// Remove hats tha the player doesn't own
					for (int i = 0; i < m_hatDescriptions.size(); i++)
					{
						if (m_hatDescriptions[i].unlockApp != 0)
						{
							if (!Network::getInstance()->userOwnsApp(m_hatDescriptions[i].unlockApp))
							{
								m_hatDescriptions.erase(m_hatDescriptions.begin() + i);
								i--;
							}
						}
					}
					
					std::shared_ptr<ScrollableContentList> hatList = std::make_shared<ScrollableContentList>(UIPosition(hatListRect));
					contentGroup->addChild(hatList);
					m_hatList = hatList;
					const size_t itemCap = 10;
					const size_t itemCount = m_hatDescriptions.size();
					const int itemsPerRow = 4;
					const float edgePadding = 20.f;
					const float itemPadding = 30.f;
					const float itemSize = ((hatListRect.right - hatListRect.left) - edgePadding * 2 - (itemsPerRow - 1) * itemPadding) / itemsPerRow;
					const D2D1_RECT_F itemRect = D2D1::RectF(0.f, 0.f, itemSize, itemSize);
					hatList->setContentHeight((itemSize + itemPadding) * ceil((float)itemCap / itemsPerRow) - itemPadding + edgePadding * 2);
					{ // items
						m_hat_listComponents.resize(itemCount);
						for (size_t i = 0; i < itemCap; i++)
						{
							HatDescription desc;
							if (i < itemCount)
								desc = m_hatDescriptions[i];
							std::shared_ptr<UIGroup> itemGroup = std::make_shared<UIGroup>();
							itemGroup->setUIPosition(UIPosition(itemRect)); // list need a rect to position items correctly
							itemGroup->setTranslation(
								hatListRect.left + edgePadding + float(i % itemsPerRow) * (itemSize + itemPadding),
								hatListRect.top + edgePadding + float(i / itemsPerRow) * (itemSize + itemPadding));
							m_hatList->addItem(itemGroup);
							{ // bounding area
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(insetRect(itemRect, -itemPadding / 2)));
								itemGroup->addChild(node);
								node->setSolidFillColor(UIPalette::Transparent);
								if (i < itemCount)
									m_hat_listComponents[i].boundingArea = node;
							}
							{ // background
								std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(itemRect));
								itemGroup->addChild(node);
								node->setSolidFillColor(Color(0x2b212a, 1.f));
								node->setSolidOutline(Color(0x3e3546, 1.f), 15.f);
								node->setRoundness(10.f);
								if (i < itemCount)
									m_hat_listComponents[i].highlight = node;
							}
							{ // icon
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<Image> node = std::make_shared<Image>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center));
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								node->load(str2wstr(desc.iconName));
								if (i < itemCount)
									m_hat_listComponents[i].icon = node;
							}
							{ // lock icon
								const float padding = 7.5f;
								const D2D1_RECT_F greyoutSize = D2D1::RectF(padding, padding, itemSize - padding, itemSize - padding);
								std::shared_ptr<UIRectangle> greyout = std::make_shared<UIRectangle>(UIPosition(greyoutSize));
								itemGroup->addChild(greyout);
								greyout->setSolidFillColor(Color(0.1f, 0.1f, 0.1f, 0.6f));
								if (i < itemCount)
									listComponents[i].greyout = greyout;

								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), iconRect.size(), HorAlign::Center, VerAlign::Center), L"Lobby_Lock.svg");
								node->setTranslation(iconRect.center());
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].lockIcon = node;

								greyout->setVisibility(desc.isLocked);
								node->setVisibility(desc.isLocked);
							}
							{ // Xbox Y select icon
								float2 size(45, 45);
								UIRect iconRect = insetRect(itemRect, 20.f);
								std::shared_ptr<SVGLoader> node = std::make_shared<SVGLoader>(UIPosition(float2(), size), L"Xbox_Y_Normal.svg");
								node->setTranslation(float2(iconRect.left, iconRect.top));
								node->setVisibility(false);
								itemGroup->addChild(node);
								if (i < itemCount)
									listComponents[i].controlerSelectIcon = node;
							}
						}
					}
				}
			}
		}
		{ // footer
			float footWidth = 720.f;
			float footIndent = 33.f;
			std::shared_ptr<UIGroup> footerGroup = fNewParentScope(parent);
			footerGroup->setTranslation(0, bodySize.y - indent / 2 + footIndent);
			{ // background
				std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
				footerGroup->addChild(node);
				node->setSolidFillColor(Color(0x3e3546, 1.f));
				node->createShape({
					float2(footWidth / 2, -footIndent),
					float2(footWidth / 2 - footIndent, 0),
					float2(-footWidth / 2 + footIndent, 0),
					float2(-footWidth / 2, -footIndent),
					});
			}
			std::shared_ptr<UIGroup> buttonGroup = fNewParentScope(footerGroup);
			const float buttonIndent = 20.f;
			const float shadowOffset = 6.f;
			const float buttonOffsetX = -5.f;
			float nodePositionX = 0.f; // half width of all buttons
			{ // LB button
				float2 size(54.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset / 2);

				std::shared_ptr<UIButton> button = std::make_shared<UIButton>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				m_lbButtonReference = button;
				buttonGroup->addChild(button);
				button->setTranslation(pos);
				button->setEdgeIndentation(0.f, buttonIndent, buttonIndent, 0.f);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(0.f);
				button->setColor(Color(0x625565, 1.f), UIPalette::Transparent, UIPalette::White);
				button->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"LB");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Settings button
				float2 size(131.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UIButton> button = std::make_shared<UIButton>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Settings] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(0.f, 0.f, buttonIndent, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0x2d71b7, 1.f), Color(0x2b3c75, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"SETTINGS");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Damage button
				float2 size(157.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UIButton> button = std::make_shared<UIButton>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Damage] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(buttonIndent, 0.f, 0.f, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0xf79617, 1.f), Color(0xfb6b1d, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"THROWABLE");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Movement button
				float2 size(157.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UIButton> button = std::make_shared<UIButton>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Movement] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(buttonIndent, buttonIndent, 0.f, 0.f);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0xf79617, 1.f), Color(0xfb6b1d, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"MOVEMENT");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Melee button
				float2 size(97.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UIButton> button = std::make_shared<UIButton>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Melee] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(0.f, 0.f, buttonIndent, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0xf79617, 1.f), Color(0xfb6b1d, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"MELEE");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // Hats button
				float2 size(131.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset);

				std::shared_ptr<UIButton> button = std::make_shared<UIButton>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				buttonGroup->addChild(button);
				m_setupTabButtons[(int)SetupTabs::Hats] = button;
				button->setTranslation(pos);
				button->setEdgeIndentation(buttonIndent, 0.f, 0.f, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(shadowOffset);
				button->setColor(Color(0xb85dcf, 1.f), Color(0x8a30a1, 1.f), UIPalette::White);
				button->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"HATS");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			{ // RB button
				float2 size(54.f, 35.f);
				float2 pos(nodePositionX + size.x / 2, -shadowOffset / 2);

				std::shared_ptr<UIButton> button = std::make_shared<UIButton>(UIPosition(float2(), size, HorAlign::Center, VerAlign::Center));
				m_rbButtonReference = button;
				buttonGroup->addChild(button);
				button->setTranslation(pos);
				button->setEdgeIndentation(buttonIndent, 0.f, 0.f, buttonIndent);
				button->setEdgeRoundess(5.f, 8);
				button->setShadowOffset(0.f);
				button->setColor(Color(0x625565, 1.f), UIPalette::Transparent, UIPalette::White);
				button->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), L"RB");
				button->init();

				nodePositionX += size.x + buttonOffsetX;
			}
			buttonGroup->setTranslation(-(nodePositionX - buttonOffsetX) / 2, 0); // move all button back with half width of total width. Will center all buttons.
		}
	}

	{ // Character preview
		Color col = ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(m_colorPicker_selected), ShapeLib::Mineral::PartType::Right);
		m_characterPreview.setColor(col);
		PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();
		m_characterPreview.setHat(loadoutInfo.m_hatType);
		m_characterPreview.setMeleeTool(loadoutInfo.m_meleeToolType);
		m_characterPreview.setExplosionTool(loadoutInfo.m_explosionToolType);
		m_characterPreview.setMovementTool(loadoutInfo.m_movementToolType);
		m_characterPreview.setCameraDistance(1.2f);

		if (m_activeSetupTab == LobbyV2UIState::SetupTabs::Melee)
			m_characterPreview.swapToolToMelee();
		else if (m_activeSetupTab == LobbyV2UIState::SetupTabs::Damage)
			m_characterPreview.swapToolToExplosive();
	}

	setActiveSetupTab(SetupTabs::Damage);
	setVisibleDamageTool(0);
	setVisibleMeleeTool(0);
	setVisibleMovementTool(0);
	setVisibleHat(0);
}

void LobbyV2UIState::init()
{
}

void LobbyV2UIState::destruct()
{
}

void LobbyV2UIState::update(float dt)
{
	CommonMenuFoundation::update(dt);

	if (m_groupMatchmakingWidget->isVisible())
		m_groupMatchmakingWidget->update(dt);

	if (m_exitPopup->isVisible())
		m_exitPopup->updateButtons(dt);

	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();

	if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK))
	{
		m_exitPopup->setVisibility(true);
	}
	else if (!lobbyManager.isConnectedToMatchLobby()) {
		// In wrong state, pop back one.
		pop_one(false);
	}

	//Settings button
	if (m_groupMatchmakingWidget->settingsButtonPressed()) {
		push<SettingsUIState>();
	}

	// Controller Button Logic
	if (GP::getInstance()->gamePadPressed(GamePadButton::X)) {
		Network::getInstance()->getLobbyManager().getLobby().requestBot();
	}

	if (m_exitPopup->isYesButtonPressed())
	{
		// Request to leave lobby
		lobbyManager.leaveMatchLobby();
		pop_one(false);
	}
	else if (m_exitPopup->isNoButtonPressed())
	{
		m_exitPopup->setVisibility(false);
		m_exitPopup->setNoButtonPressed(false);
	}

	// update ready button
	updateReadyButton(dt);

	// color picker shards interaction
	updateColorPicker(dt);

	// update Lobby State UI if changed
	updateLobbyStateUI();

	// update lobby players
	updateLobbyPlayers(dt);

	// update lobby settings
	updateLobbySettings(dt);

	// Handle setup tabs
	updateSetupTabLogic(dt);

	// update background mole
	updateCharacterOverview(dt);
}

void LobbyV2UIState::draw()
{
	// Draw background
	if (m_backgroundTexture.isLoaded()) {
		float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

		float x = (float)Graphics::getInstance()->getClientSize().x / 16;
		float y = (float)Graphics::getInstance()->getClientSize().y / 9;
		float2 fitBackgroundSize = (x > y ?
			float2(1.f, x / y) :
			float2(y / x, 1.f));

		float2 mousePos = float2((float)IO::get()->getMouseCoordinates().x, (float)IO::get()->getMouseCoordinates().y);
		float2 normMouseOffsetToCenter = float2(0.5f, 0.5f) - (mousePos / clientSize);

		const float backgroundPanningScale = 0.01f;
		const float2 backgroundSize = fitBackgroundSize * (1.f + backgroundPanningScale);
		const float2 backgroundOffset = normMouseOffsetToCenter * backgroundPanningScale;
		const float2 topLeftUV = float2(0.5f, 0.5f) - backgroundSize / 2 + backgroundOffset;
		const float2 bottomRightUV = float2(0.5f, 0.5f) + backgroundSize / 2 + backgroundOffset;

		Graphics::getInstance()->debugDraw_srvOnBackground(m_backgroundTexture.get().getSRV(), topLeftUV, bottomRightUV);
	}

	// Draw character overview
	m_characterPreview.draw();
}

void LobbyV2UIState::drawUI()
{
	Graphics2D::BeginDraw();

	/*
	* Background needs to be drawn before the deferred rendering stage.
	* Using debugDraw_srvOnBackground instead of:
	* CommonMenuFoundation::drawUI_background();
	*/

	// Stuff to draw
	m_UIRoot->render();
	m_groupMatchmakingWidget->render();
	m_exitPopup->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void LobbyV2UIState::applyLocalizedTexts()
{
	// Ready button
	if (m_UIReadyButton)
		m_UIReadyButton->updateText(Localization::getWString(L"ui.lobby.ready"));

	// Invite button inside lobby state header
	if (m_lobbyState_inviteButton)
		m_lobbyState_inviteButton->updateText(Localization::getWString(L"ui.lobby.invite"));

	// Controller hint buttons
	if (m_lbButtonReference)
		m_lbButtonReference->updateText(L"LB");
	if (m_rbButtonReference)
		m_rbButtonReference->updateText(L"RB");

	// Setup tab buttons
	if (m_setupTabButtons[(int)SetupTabs::Settings])
		m_setupTabButtons[(int)SetupTabs::Settings]->updateText(Localization::getWString(L"ui.common.settings"));
	if (m_setupTabButtons[(int)SetupTabs::Damage])
		m_setupTabButtons[(int)SetupTabs::Damage]->updateText(Localization::getWString(L"ui.category.throwable"));
	if (m_setupTabButtons[(int)SetupTabs::Movement])
		m_setupTabButtons[(int)SetupTabs::Movement]->updateText(Localization::getWString(L"ui.category.movement"));
	if (m_setupTabButtons[(int)SetupTabs::Melee])
		m_setupTabButtons[(int)SetupTabs::Melee]->updateText(Localization::getWString(L"ui.category.melee"));
	if (m_setupTabButtons[(int)SetupTabs::Hats])
		m_setupTabButtons[(int)SetupTabs::Hats]->updateText(Localization::getWString(L"ui.category.hats"));

	// Settings tab reset button
	if (m_settingsTab.resetButton)
		m_settingsTab.resetButton->updateText(Localization::getWString(L"ui.common.reset"));

	// Settings tab lock label and button
	if (m_settingsTab.lockSettingsLabel)
	{
		m_settingsTab.lockSettingsLabel->setText(Localization::getWString(L"ui.lobby.lock_settings"));
	}
	if (m_settingsTab.lockSettings)
	{
		std::wstring text;
		if (m_lobbySettings_local.settingLocked)
		{
			text = Localization::getWString(L"ui.common.locked");
		}
		else
		{
			text = Localization::getWString(L"ui.common.unlocked");
		}
		m_settingsTab.lockSettings->updateText(text);
	}

	// Per-player UI buttons (Add bot / Kick)
	for (auto& p : m_playerUIs)
	{
		if (!p)
			continue;
		if (p->addBotButton)
			p->addBotButton->updateText(Localization::getWString(L"ui.lobby.add_bot"));
		if (p->kickButton)
			p->kickButton->updateText(Localization::getWString(L"ui.lobby.kick"));
	}

	// Refresh tool descriptions if currently visible (to reflect new language)
	for (auto& desc : m_damageToolDescriptions)
	{
		switch (desc.type)
		{
		case ExplosionToolType::Dynamite:
			desc.name = Localization::getWString(L"ui.tools.dynamite");
			desc.description = Localization::getWString(L"ui.tools.descriptions.dynamite");
			desc.statType = Localization::getWString(L"ui.tools.stats.explosive");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.arc");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.timer");
			break;
		case ExplosionToolType::RocketLauncher:
			desc.name = Localization::getWString(L"ui.tools.rocket");
			desc.description = Localization::getWString(L"ui.tools.descriptions.rocket");
			desc.statType = Localization::getWString(L"ui.tools.stats.explosive");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.homing");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.impact");
			break;
		case ExplosionToolType::MagneticBomb:
			desc.name = Localization::getWString(L"ui.tools.magnetic");
			desc.description = Localization::getWString(L"ui.tools.descriptions.magnetic");
			desc.statType = Localization::getWString(L"ui.tools.stats.magnetic");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.arc");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.timer");
			break;
		case ExplosionToolType::DetonableSticky:
			desc.name = Localization::getWString(L"ui.tools.detonable");
			desc.description = Localization::getWString(L"ui.tools.descriptions.detonable");
			desc.statType = Localization::getWString(L"ui.tools.stats.explosive");
			desc.statMovement = Localization::getWString(L"ui.tools.stats.arc");
			desc.statDetonation = Localization::getWString(L"ui.tools.stats.controlled");
			break;
		default: break;
		}
		if (m_damageTools_descComponents.title) m_damageTools_descComponents.title->setText(desc.name);
		if (m_damageTools_descComponents.description) m_damageTools_descComponents.description->setText(desc.description);
		if (m_damageTools_descComponents.statType) m_damageTools_descComponents.statType->setText(desc.statType);
		if (m_damageTools_descComponents.statMovement) m_damageTools_descComponents.statMovement->setText(desc.statMovement);
		if (m_damageTools_descComponents.statDetonation) m_damageTools_descComponents.statDetonation->setText(desc.statDetonation);
	}
	for (auto& desc : m_movementToolDescriptions)
	{
		switch (desc.type)
		{
		case MovementToolType::Grapple:
			desc.name = Localization::getWString(L"ui.tools.grapple");
			desc.description = Localization::getWString(L"ui.tools.descriptions.grapple");
			break;
		case MovementToolType::Jetpack:
			desc.name = Localization::getWString(L"ui.tools.jetpack");
			desc.description = Localization::getWString(L"ui.tools.descriptions.jetpack");
			break;
		default: break;
		}
		if (m_movementTools_descComponents.title) m_movementTools_descComponents.title->setText(desc.name);
		if (m_movementTools_descComponents.description) m_movementTools_descComponents.description->setText(desc.description);
	}
	for (auto& desc : m_meleeToolDescriptions)
	{
		switch (desc.type)
		{
		case MeleeToolType::Pickaxe:
			desc.name = Localization::getWString(L"ui.tools.pickaxe");
			desc.description = Localization::getWString(L"ui.tools.descriptions.pickaxe");
			break;
			case MeleeToolType::Shovel:
			desc.name = Localization::getWString(L"ui.tools.shovel");
			desc.description = Localization::getWString(L"ui.tools.descriptions.shovel");
			break;
		case MeleeToolType::Drill:
			desc.name = Localization::getWString(L"ui.tools.drill");
			desc.description = Localization::getWString(L"ui.tools.descriptions.drill");
			break;
		default: break;
		}
		if (m_meleeTools_descComponents.title) m_meleeTools_descComponents.title->setText(desc.name);
		if (m_meleeTools_descComponents.description) m_meleeTools_descComponents.description->setText(desc.description);
	}
}

void LobbyV2UIState::play()
{
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	setLocalSettings(lobbyCom.getLobbySettings());

	m_lobbyStateUI->setTitle(str2wstr(lobbyCom.getLobbyName()));

	applyLocalizedTexts();
}

void LobbyV2UIState::pause()
{
}

void LobbyV2UIState::restart()
{
}

void LobbyStateUI::refreshUI()
{
	m_group->clearChildren();

	const float edgeIndent = 25.f;
	UIRect bodyRect = UIRect(m_UIPosition.getRect()).inset(-edgeIndent);
	float2 bodySize = bodyRect.size();

	const float2 headerSize(bodySize.x / 2, edgeIndent * 2);
	const D2D1_RECT_F headerRect = D2D1::RectF(bodyRect.center().x - headerSize.x / 2, bodyRect.top - edgeIndent, bodyRect.center().x + headerSize.x / 2, bodyRect.top + edgeIndent);
	const D2D1_RECT_F footerRect = D2D1::RectF(bodyRect.center().x - headerSize.x / 2, bodyRect.bottom - edgeIndent, bodyRect.center().x + headerSize.x / 2, bodyRect.bottom + edgeIndent);
	{ // background
		std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
		m_group->addChild(node);
		node->getFillBrush().createLinearGradient(float2(bodyRect.left, 0), float2(bodyRect.right, 0), {
			{0.0f, D2D1::ColorF(UIPalette::V2::Purple.m_color, 1.f)},
			{0.5f, D2D1::ColorF(UIPalette::V2::DarkPurple.m_color, 1.f)},
			{1.0f, D2D1::ColorF(UIPalette::V2::Purple.m_color, 1.f)},
			});
		node->createShape({
			float2(bodyRect.left, bodyRect.top + edgeIndent),
			float2(bodyRect.left + edgeIndent, bodyRect.top),
			float2(bodyRect.right - edgeIndent, bodyRect.top),
			float2(bodyRect.right, bodyRect.top + edgeIndent),
			float2(bodyRect.right, bodyRect.bottom - edgeIndent),
			float2(bodyRect.right - edgeIndent, bodyRect.bottom),
			float2(bodyRect.left + edgeIndent, bodyRect.bottom),
			float2(bodyRect.left, bodyRect.bottom - edgeIndent),
			float2(bodyRect.left, bodyRect.top + edgeIndent),
			float2(bodyRect.left + edgeIndent, bodyRect.top + edgeIndent),
			float2(bodyRect.left + edgeIndent, bodyRect.bottom - edgeIndent),
			float2(bodyRect.right - edgeIndent, bodyRect.bottom - edgeIndent),
			float2(bodyRect.right - edgeIndent, bodyRect.top + edgeIndent)
			});
	}
	{ // background fade
		std::shared_ptr<UIRectangle> node = std::make_shared<UIRectangle>(UIPosition(bodyRect.inset(edgeIndent)));
		m_group->addChild(node);
		node->setSolidFillColor(UIPalette::V2::FadedDarkPurple);
	}
	{ // background upper
		std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
		m_group->addChild(node);
		node->setSolidFillColor(UIPalette::V2::Purple);
		node->createShape({
			float2(headerRect.left + edgeIndent * 2, headerRect.top),
			float2(headerRect.right - edgeIndent * 2, headerRect.top),
			float2(headerRect.right, headerRect.bottom),
			float2(headerRect.left, headerRect.bottom),
			});
	}
	{ // background lower
		std::shared_ptr<UIShape> node = std::make_shared<UIShape>();
		m_group->addChild(node);
		node->setSolidFillColor(UIPalette::V2::Purple);
		node->createShape({
			float2(footerRect.left, footerRect.top),
			float2(footerRect.right, footerRect.top),
			float2(footerRect.right - edgeIndent * 2, footerRect.bottom),
			float2(footerRect.left + edgeIndent * 2, footerRect.bottom),
			});
	}
	{ // title text
		std::shared_ptr<Text> node = std::make_shared<Text>(
			UIPosition(headerRect),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), headerSize.y - 10.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			m_title);
		node->setColor(UIPalette::White);
		m_group->addChild(node);
		m_titleTextUI = node;
	}
}

void LobbyStateUI::setTitle(std::wstring text)
{
	m_title = text;
	if (m_titleTextUI)
		m_titleTextUI->setText(m_title);
}

LobbyStateUI::LobbyStateUI(UIPosition position)
{
	m_group = std::make_shared<UIGroup>();
	UIComponent::addChild(m_group);

	setUIPosition(position);
}
