#include "pch.h"
#include "ChallengeModeUIState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Network.h"
#include "Localization.h"

ChallengeModeUIState::ChallengeModeUIState() : StateItem("ChallengeModeUIState")
{
	const float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(
		GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT),
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 30.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.common.back"), 10.0f);

	m_title = std::make_shared<Text>(
		GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom),
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 60.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.challenge_mode.title"));
	m_title->setTranslation(screenSize.x / 2, 200);
	m_title->setIsRootParent();

	m_group = std::make_shared<UIGroup>();
	m_group->setIsRootParent();

	// Setup group matchmaking widget
	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>(GridPosition());
	m_groupMatchmakingWidget->setTranslation(screenSize.x - 300.f, screenSize.y - 50.f);
	m_groupMatchmakingWidget->setIsRootParent();

	// Start Button
	m_startButton = std::make_shared<UIButton>(GridPosition(float2(screenSize.x / 2, screenSize.y * 0.75f), float2(200, 40), HorAlign::Center, VerAlign::Center));
	m_startButton->setText(
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), 
		Localization::getInstance().getWString(L"ui.challenge_mode.start_button_text"));
	m_startButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_startButton->setEdgeRoundess(10.f, 8);
	m_startButton->init();
	m_group->addChild(m_startButton);

	// Leaderboard Widget
	m_leaderboardWidget = std::make_shared<UILeaderboard>(GridPosition(float2(), float2(600, 400), HorAlign::Center, VerAlign::Center));
	m_leaderboardWidget->setTranslation(float2(screenSize.x / 2, screenSize.y / 2 - 50.f));
	m_group->addChild(m_leaderboardWidget);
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

	LobbyManager& lobbyMan = Network::getInstance()->getLobbyManager();

	if (lobbyMan.isReadyToDisplayLobby()) {
		push<LobbyV2UIState>();
	}

	// Back button
	if (Controls::controlDown(Controls::BACK))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || Controls::controlReleased(Controls::BACK))
	{
		m_backButton->setGamepadDown(false);
		pop_one(false);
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
	m_backButton->render();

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
