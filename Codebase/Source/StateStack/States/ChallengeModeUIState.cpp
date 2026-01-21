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

	{ // Rules Widget
		UIRect rulesRect = UIRect(float2(), float2(600, 500), HorAlign::Right, VerAlign::Center).move(-10.f, 0.f);
		m_rulesWidget = std::make_shared<UIChallengeMode_Rules>(UIPosition(rulesRect));
		m_rulesWidget->setTranslation(float2(screenSize.x / 2, screenSize.y / 2));
		m_group->addChild(m_rulesWidget);

		{ // Start Button
			m_startButton = std::make_shared<UIButton>(UIPosition(rulesRect.edge(HorAlign::Center, VerAlign::Bottom) + float2(0.f, 10.f), float2(220.f, 30.f), HorAlign::Center, VerAlign::Top));
			m_startButton->setText(
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				Localization::getInstance().getWString(L"ui.challenge_mode.start_button_text"));
			m_startButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
			m_startButton->setEdgeRoundess(10.f, 8);
			m_startButton->init();
			m_rulesWidget->addChild(m_startButton);
		}
	}

	{ // Leaderboard Widget
		UIRect leaderboardRect = UIRect(float2(), float2(600, 500), HorAlign::Left, VerAlign::Center).move(10.f, 0.f);
		m_leaderboardWidget = std::make_shared<UIChallengeMode_Leaderboard>(UIPosition(leaderboardRect));
		m_leaderboardWidget->setTranslation(float2(screenSize.x / 2, screenSize.y / 2));
		m_group->addChild(m_leaderboardWidget);

		float2 filterButtonSize(150.f, 30.f);
		float filterButtonCornerIndent = filterButtonSize.y * 0.5f;
		std::shared_ptr<UIGroup> filterButtonGroup = std::make_shared<UIGroup>();
		m_leaderboardWidget->addChild(filterButtonGroup);
		filterButtonGroup->setTranslation(leaderboardRect.edge(HorAlign::Center, VerAlign::Bottom) + float2(0.f, 10.f));
		float filterButtonOffsetX = 0.f;
		{ // filter button, global
			std::shared_ptr<UIButton> shape = std::make_shared<UIButton>(UIPosition(float2(), filterButtonSize, HorAlign::Left, VerAlign::Top));
			shape->setText(
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				Localization::getInstance().getWString(L"ui.challenge_mode.filter_global"));
			shape->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
			shape->setEdgeIndentation(0.f, filterButtonCornerIndent, filterButtonCornerIndent, 0.f);
			shape->setEdgeRoundess(5.f, 8);
			shape->init();
			shape->setTranslation(filterButtonOffsetX, 0.f);
			filterButtonGroup->addChild(shape);
			m_filterButton_global = shape;
			filterButtonOffsetX += shape->getUIPosition().getRect().width() - 0.f;
		}
		{ // filter button, local
			std::shared_ptr<UIButton> shape = std::make_shared<UIButton>(UIPosition(float2(), filterButtonSize, HorAlign::Left, VerAlign::Top));
			shape->setText(
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				Localization::getInstance().getWString(L"ui.challenge_mode.filter_local"));
			shape->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
			shape->setEdgeIndentation(0.f, 0.f, filterButtonCornerIndent, filterButtonCornerIndent);
			shape->setEdgeRoundess(5.f, 8);
			shape->init();
			shape->setTranslation(filterButtonOffsetX, 0.f);
			filterButtonGroup->addChild(shape);
			m_filterButton_local = shape;
			filterButtonOffsetX += shape->getUIPosition().getRect().width() - 0.f;
		}
		{ // filter button, friends
			std::shared_ptr<UIButton> shape = std::make_shared<UIButton>(UIPosition(float2(), filterButtonSize, HorAlign::Left, VerAlign::Top));
			shape->setText(
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 20.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				Localization::getInstance().getWString(L"ui.challenge_mode.filter_friends"));
			shape->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
			shape->setEdgeIndentation(filterButtonCornerIndent, 0.f, 0.f, filterButtonCornerIndent);
			shape->setEdgeRoundess(5.f, 8);
			shape->init();
			shape->setTranslation(filterButtonOffsetX, 0.f);
			filterButtonGroup->addChild(shape);
			m_filterButton_friends = shape;
			filterButtonOffsetX += shape->getUIPosition().getRect().width();
		}
		filterButtonGroup->move(float2(-filterButtonOffsetX / 2, 0.f));

		m_filterButton_global->setPressed(m_leaderboardWidget->getListFilter() == UIChallengeMode_Leaderboard::ListFilter::Global);
		m_filterButton_local->setPressed(m_leaderboardWidget->getListFilter() == UIChallengeMode_Leaderboard::ListFilter::GlobalAroundUser);
		m_filterButton_friends->setPressed(m_leaderboardWidget->getListFilter() == UIChallengeMode_Leaderboard::ListFilter::Friends);
	}

	// Setup Controller Mapping
	m_startButton->setControllerSelected(true);
	m_startButton->setNeighbour(UINode::Neighbour::right, m_filterButton_global);
	m_filterButton_global->setNeighbour(UINode::Neighbour::left, m_startButton);
	m_filterButton_global->setNeighbour(UINode::Neighbour::right, m_filterButton_local);
	m_filterButton_local->setNeighbour(UINode::Neighbour::left, m_filterButton_global);
	m_filterButton_local->setNeighbour(UINode::Neighbour::right, m_filterButton_friends);
	m_filterButton_friends->setNeighbour(UINode::Neighbour::left, m_filterButton_local);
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

	m_filterButton_friends->updateInteraction(dt);
	if (!m_filterButton_friends->isPressed() && m_filterButton_friends->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_filterButton_friends->setPressed(true);
		m_filterButton_global->setPressed(false);
		m_filterButton_local->setPressed(false);
		m_leaderboardWidget->setListFilter(UIChallengeMode_Leaderboard::ListFilter::Friends);
	}

	m_filterButton_global->updateInteraction(dt);
	if (!m_filterButton_global->isPressed() && m_filterButton_global->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_filterButton_friends->setPressed(false);
		m_filterButton_global->setPressed(true);
		m_filterButton_local->setPressed(false);
		m_leaderboardWidget->setListFilter(UIChallengeMode_Leaderboard::ListFilter::Global);
	}

	m_filterButton_local->updateInteraction(dt);
	if (!m_filterButton_local->isPressed() && m_filterButton_local->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_filterButton_friends->setPressed(false);
		m_filterButton_global->setPressed(false);
		m_filterButton_local->setPressed(true);
		m_leaderboardWidget->setListFilter(UIChallengeMode_Leaderboard::ListFilter::GlobalAroundUser);
	}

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
	if (m_leaderboardWidget)
		m_leaderboardWidget->refetchLeaderboard();
}

void ChallengeModeUIState::pause()
{
}

void ChallengeModeUIState::restart()
{
}
