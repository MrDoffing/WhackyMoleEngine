#include "pch.h"
#include "PlayModeUIState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Network.h"
#include "Localization.h"

void PlayModeUIState::updateHover()
{
	if (m_selectedButton == 0)
	{
		m_lobbyListCard->setGamepadSelect(false);
		m_quickplayCard->setGamepadSelect(true);
		m_sandboxCard->setGamepadSelect(false);
		m_challengeCard->setGamepadSelect(false);
	}
	else if (m_selectedButton == 1)
	{
		m_lobbyListCard->setGamepadSelect(true);
		m_quickplayCard->setGamepadSelect(false);
		m_sandboxCard->setGamepadSelect(false);
		m_challengeCard->setGamepadSelect(false);
	}
	else if (m_selectedButton == 2)
	{
		m_lobbyListCard->setGamepadSelect(false);
		m_quickplayCard->setGamepadSelect(false);
		m_sandboxCard->setGamepadSelect(true);
		m_challengeCard->setGamepadSelect(false);
	}
	else if (m_selectedButton == 3)
	{
		m_lobbyListCard->setGamepadSelect(false);
		m_quickplayCard->setGamepadSelect(false);
		m_sandboxCard->setGamepadSelect(false);
		m_challengeCard->setGamepadSelect(true);
	}
}

PlayModeUIState::PlayModeUIState() : StateItem("PlayModeUIState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, Localization::getInstance().getWString(L"ui.common.back"), 10.0f);
	m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, Localization::getInstance().getWString(L"ui.play_mode.title"));
	m_title->setTranslation(screenSize.x / 2, 200);
	m_title->setIsRootParent();


	m_group = std::make_shared<UIGroup>();
	m_group->setIsRootParent();
	m_group->setTranslation(screenSize / 2);

	struct CardItem {
		std::shared_ptr<SelectionCard>& card;
		std::wstring iconSvg;
		std::wstring title;
		std::wstring description;
	};
	const std::vector<CardItem> cards = {
		{ m_quickplayCard, L"Flag.svg", Localization::getInstance().getWString(L"ui.play_mode.quickplay.title"), Localization::getInstance().getWString(L"ui.play_mode.quickplay.description") },
		{ m_lobbyListCard, L"listIcon.svg", Localization::getInstance().getWString(L"ui.play_mode.lobby_list.title"), Localization::getInstance().getWString(L"ui.play_mode.lobby_list.description")},
		{ m_sandboxCard, L"depositIcon.svg", Localization::getInstance().getWString(L"ui.play_mode.sandbox.title"), Localization::getInstance().getWString(L"ui.play_mode.sandbox.description") },
		{ m_challengeCard, L"depositIcon.svg", Localization::getInstance().getWString(L"ui.play_mode.challenge.title"), Localization::getInstance().getWString(L"ui.play_mode.challenge.description") }
	};
	const int nrOfCards = (int)cards.size();
	const float2 cardSize(300, 450);
	const float cardOffsetX = 40.f;
	const float2 fullSize = cardSize * nrOfCards + float2(cardOffsetX, 0) * (nrOfCards - 1);
	const float skewRange = 20.f;
	float skewSum = 0.f;
	std::vector<float> skewOffsets;
	for (size_t i = 0; i < cards.size(); i++) {
		float skew = -skewRange / 2 + (skewRange / (nrOfCards - 1)) * i;
		skewOffsets.push_back(tan(DegreeToRadian(skew)) * cardSize.x);
		skewSum += abs(skewOffsets.back());
	}
	float skewOffset = skewSum / 2;
	for (size_t i = 0; i < cards.size(); i++)
	{
		skewOffset += skewOffsets[i] / 2;
		const CardItem& item = cards[i];
		const float skew = -skewRange / 2 + (skewRange / (nrOfCards - 1)) * i;
		item.card = std::make_shared<SelectionCard>(item.iconSvg, item.title, item.description);
		item.card->setSkew(0, skew);
		item.card->setTranslation(-fullSize.x / 2 + (fullSize.x / (2 * nrOfCards)) + (fullSize.x / nrOfCards) * (&item - &cards[0]), skewOffset);
		m_group->addChild(item.card);
		skewOffset += skewOffsets[i] / 2;
	}

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>(GridPosition());
	m_groupMatchmakingWidget->setTranslation(screenSize.x - 300.f, screenSize.y - 50.f);
	m_groupMatchmakingWidget->setIsRootParent();
}

void PlayModeUIState::init()
{
}

void PlayModeUIState::destruct()
{
}

void PlayModeUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);
	m_groupMatchmakingWidget->update(dt);

	bool multiplayerCardsLocked = !Network::getInstance()->m_steamConnected;
	m_lobbyListCard->setLocked(multiplayerCardsLocked);
	m_quickplayCard->setLocked(multiplayerCardsLocked);

	if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby()) {
		push<LobbyV2UIState>();
	}

	// Back button
	if (Controls::controlDown(Controls::BACK))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || Controls::controlReleased(Controls::BACK))
	{
		m_backButton->setGamepadDown(false);
		pop_multi<StartUIState>(false);
	}

	if (Controls::usingGamePad())
	{
		if (m_selectedButton == -1) {
			m_selectedButton = 1;
			updateHover();
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_RIGHT)) {
			m_selectedButton = min(m_selectedButton + 1, 2);
			updateHover();
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_LEFT)) {
			m_selectedButton = max(m_selectedButton - 1, 0);
			updateHover();
		}
	}

	bool lobbyListClicked = false;
	if (Controls::usingGamePad() && m_selectedButton == 1)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_lobbyListCard->setGamepadSelect(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_lobbyListCard->setGamepadSelect(false);
			lobbyListClicked = true;
		}
	}
	m_lobbyListCard->updateInteraction(dt);
	if ((m_lobbyListCard->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) || lobbyListClicked) {
		StateItem::push<LobbyListUIState>();
	}

	bool quickplayClicked = false;
	if (Controls::usingGamePad() && m_selectedButton == 0)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_quickplayCard->setGamepadSelect(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_quickplayCard->setGamepadSelect(false);
			quickplayClicked = true;
		}
	}
	m_quickplayCard->updateInteraction(dt);
	if ((m_quickplayCard->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) || quickplayClicked) {
		StateItem::push<QuickplayUIState>();
	}

	bool sandboxClicked = false;
	if (Controls::usingGamePad() && m_selectedButton == 2)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_sandboxCard->setGamepadSelect(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_sandboxCard->setGamepadSelect(false);
			sandboxClicked = true;
		}
	}
	m_sandboxCard->updateInteraction(dt);
	if ((m_sandboxCard->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) || sandboxClicked) {
		// Setup sandbox lobby
		Network::getInstance()->getLobbyManager().createLobby_Sandbox();
	}

	bool challengeClicked = false;
	if (Controls::usingGamePad() && m_selectedButton == 2)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_challengeCard->setGamepadSelect(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_challengeCard->setGamepadSelect(false);
			challengeClicked = true;
		}
	}
	m_challengeCard->updateInteraction(dt);
	if ((m_challengeCard->checkMouseClick() && !m_groupMatchmakingWidget->checkMouseIntersection()) || challengeClicked) {
		// Go to challenge mode state
		// TODO
	}
}

void PlayModeUIState::draw()
{
}

void PlayModeUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_title->render();
	m_backButton->render();

	m_group->render();

	m_groupMatchmakingWidget->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void PlayModeUIState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void PlayModeUIState::pause()
{
}

void PlayModeUIState::restart()
{
}

