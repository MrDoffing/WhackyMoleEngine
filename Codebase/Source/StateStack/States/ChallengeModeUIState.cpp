#include "pch.h"
#include "ChallengeModeUIState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Network.h"
#include "Localization.h"
#include "UIFonts.h"

ChallengeModeUIState::ChallengeModeUIState() : StateItem("ChallengeModeUIState")
{
	const float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_title = std::make_shared<Text>(
		UIPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom),
		UITextFormats::CreateFormat(UIFonts::GameUI::General(), 60.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.challenge_mode.title"));
	m_title->setTranslation(screenSize.x / 2, 200);
	m_title->setIsRootParent();

	m_group = std::make_shared<UIGroup>();
	m_group->setIsRootParent();

	// Setup group matchmaking widget
	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setIsRootParent();

	// Start Button
	m_startButton = std::make_shared<UIButton>(UIPosition(float2(screenSize.x / 2, screenSize.y * 0.75f), float2(200, 40), HorAlign::Center, VerAlign::Center));
	m_startButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.challenge_mode.start_button_text"));
	m_startButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_startButton->setEdgeRoundess(10.f, 8);
	m_startButton->init();
	m_group->addChild(m_startButton);

	// Leaderboard Widget
	m_leaderboardWidget = std::make_shared<UILeaderboard>(UIPosition(float2(), float2(600, 400), HorAlign::Center, VerAlign::Center));
	m_leaderboardWidget->setTranslation(float2(screenSize.x / 2, screenSize.y / 2 - 50.f));
	//m_group->addChild(m_leaderboardWidget);

	m_widgetDrawing = std::make_shared<UIWidgetDrawing>();
	m_widgetDrawing->setTranslation(float2(screenSize.x / 2, screenSize.y / 2 - 50.f));
	m_group->addChild(m_widgetDrawing);
	m_widgetDrawing->load("Leaderboard/leaderboard.json");
}

void ChallengeModeUIState::init()
{
}

void ChallengeModeUIState::destruct()
{
}

void ChallengeModeUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);
	m_groupMatchmakingWidget->update(dt);

	m_widgetDrawing->update(dt);

	LobbyManager& lobbyMan = Network::getInstance()->getLobbyManager();

	if (lobbyMan.isReadyToDisplayLobby()) {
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

	m_startButton->updateInteraction(dt);
	if (m_startButton->isHovered() && Controls::controlReleased(Controls::CONFIRM))
		m_startButton->setPressed(true);
	if (m_startButton->isPressed() && m_startButton->checkPlayingAnimation() == false) {
		m_startButton->setPressed(false);
		Network::getInstance()->getLobbyManager().createLobby_ChallengeMode();
	}

	m_leaderboardWidget->updateInteraction(dt);
}

void ChallengeModeUIState::draw()
{
}

void ChallengeModeUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_title->render();

	m_group->render();

	m_groupMatchmakingWidget->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void ChallengeModeUIState::play()
{
	IO::get()->setMouseModeAbsolute();
}

void ChallengeModeUIState::pause()
{
}

void ChallengeModeUIState::restart()
{
}
