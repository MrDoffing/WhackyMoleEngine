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
	}
	else if (m_selectedButton == 1)
	{
		m_lobbyListCard->setGamepadSelect(true);
		m_quickplayCard->setGamepadSelect(false);
		m_sandboxCard->setGamepadSelect(false);
	}
	else if (m_selectedButton == 2)
	{
		m_lobbyListCard->setGamepadSelect(false);
		m_quickplayCard->setGamepadSelect(false);
		m_sandboxCard->setGamepadSelect(true);
	}
}

PlayModeUIState::PlayModeUIState() : StateItem("PlayModeUIState")
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setIsRootParent();

	m_title = std::make_shared<Text>(UIPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, Localization::getInstance().getWString(L"ui.play_mode.title"));
	m_title->setTranslation(screenSize.x / 2, 200);
	m_title->setDynamicScaling(true);
	m_title->setIsRootParent();

	float2 sectionSize(300, 450);
	m_lobbyListCard = std::make_shared<SelectionCard>(L"listIcon.svg", 
		Localization::getInstance().getWString(L"ui.play_mode.lobby_list.title"),
		Localization::getInstance().getWString(L"ui.play_mode.lobby_list.description"));
	m_lobbyListCard->setSkew(0, 0);
	m_lobbyListCard->setTranslation(0, 0);
	
	m_quickplayCard = std::make_shared<SelectionCard>(L"Flag.svg", 
		Localization::getInstance().getWString(L"ui.play_mode.quickplay.title"),
		Localization::getInstance().getWString(L"ui.play_mode.quickplay.description"));
	m_quickplayCard->setSkew(0, -10);
	m_quickplayCard->setTranslation(-sectionSize.x - 40, tan(10.f * (3.1415f / 180.f)) * sectionSize.x / 2);
	
	m_sandboxCard = std::make_shared<SelectionCard>(L"depositIcon.svg", 
		Localization::getInstance().getWString(L"ui.play_mode.sandbox.title"),
		Localization::getInstance().getWString(L"ui.play_mode.sandbox.description"));
	m_sandboxCard->setSkew(0, 10);
	m_sandboxCard->setTranslation(sectionSize.x + 40, tan(10.f * (3.1415f / 180.f)) * sectionSize.x / 2);

	m_group = std::make_shared<UIGroup>();
	m_group->setDynamicScaling(true);
	m_group->setIsRootParent();
	m_group->setTranslation(screenSize / 2);
	m_group->addChild(m_lobbyListCard);
	m_group->addChild(m_quickplayCard);
	m_group->addChild(m_sandboxCard);
}

void PlayModeUIState::init()
{
}

void PlayModeUIState::destruct()
{
}

void PlayModeUIState::update(float dt)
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
	if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK))
	{
		pop_multi<StartUIState>(false);
	}

	//Settings button
	if (m_groupMatchmakingWidget->settingsButtonPressed()) {
		push<SettingsUIState>();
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
}

void PlayModeUIState::draw()
{
}

void PlayModeUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_title->render();
	m_group->render();

	m_groupMatchmakingWidget->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void PlayModeUIState::applyLocalizedTexts()
{
	if (m_title)
		m_title->setText(Localization::getInstance().getWString(L"ui.play_mode.title"));

	if (m_lobbyListCard)
	{
		m_lobbyListCard->setTitle(Localization::getInstance().getWString(L"ui.play_mode.lobby_list.title"));
		m_lobbyListCard->setDescription(Localization::getInstance().getWString(L"ui.play_mode.lobby_list.description"));
	}
	if (m_quickplayCard)
	{
		m_quickplayCard->setTitle(Localization::getInstance().getWString(L"ui.play_mode.quickplay.title"));
		m_quickplayCard->setDescription(Localization::getInstance().getWString(L"ui.play_mode.quickplay.description"));
	}
	if (m_sandboxCard)
	{
		m_sandboxCard->setTitle(Localization::getInstance().getWString(L"ui.play_mode.sandbox.title"));
		m_sandboxCard->setDescription(Localization::getInstance().getWString(L"ui.play_mode.sandbox.description"));
	}
}

void PlayModeUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	applyLocalizedTexts();
}

void PlayModeUIState::pause()
{
}

void PlayModeUIState::restart()
{
}

