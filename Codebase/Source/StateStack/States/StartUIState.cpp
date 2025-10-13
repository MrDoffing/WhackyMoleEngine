#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"
#include "States.h"
#include "QuickplayUIState.h"
#include "Network.h"
#include "Settings.h"
#include "Localization.h"
#include "_UIWidgets.h"
#include "ShapeLib_Mineral.h"

#define NOMINMAX
#include <windows.h>
#pragma comment(lib, "Shell32.lib")
#include <ShellAPI.h>

// Local helper: format seconds as human-readable time (e.g., 1h 2m 3s)
static std::wstring toReadableTimeW(int seconds)
{
	int hours = seconds / 3600;
	int minutes = (seconds % 3600) / 60;
	int secs = seconds % 60;
	std::wstring result;
	if (hours > 0)
		result += std::to_wstring(hours) + L"h ";
	if (minutes > 0)
		result += std::to_wstring(minutes) + L"m ";
	if (secs > 0)
		result += std::to_wstring(secs) + L"s";
	if (result.empty())
		result = L"0s";
	if (!result.empty() && result.back() == L' ')
		result.pop_back();
	return result;
}

float StartUI::findLargestButtonWidth()
{
	float width = m_playButton->getButtonTextMetrics().x;

	if (width < m_arcadeButton->getButtonTextMetrics().x)
		width = m_arcadeButton->getButtonTextMetrics().x;

	if (width < m_sandboxButton->getButtonTextMetrics().x)
		width = m_sandboxButton->getButtonTextMetrics().x;

	if (width < m_howToPlayButton->getButtonTextMetrics().x)
		width = m_howToPlayButton->getButtonTextMetrics().x;

	if (width < m_settingsButton->getButtonTextMetrics().x)
		width = m_settingsButton->getButtonTextMetrics().x;

	if (width < m_creditsButton->getButtonTextMetrics().x)
		width = m_creditsButton->getButtonTextMetrics().x;

	if (width < m_discordButton->getButtonTextMetrics().x)
		width = m_discordButton->getButtonTextMetrics().x;

	if (width < m_exitButton->getButtonTextMetrics().x)
		width = m_exitButton->getButtonTextMetrics().x;

	return width;
}

void StartUI::updateQuickplaySearching(float dt)
{
	// initialize animated Y position/state for arcade row
	m_arcadeButtonY = m_buttonHeight + m_buttonPadding;
	m_arcadeButtonYTarget = m_buttonHeight + m_buttonPadding;
	//m_searching_animGroup->setTranslation(float2(0.0f, m_arcadeButtonY));

	// Update searching UI when in matchmaking
	{
		I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
		const bool inMatchmakingNow = matchmaker.getMatchmakingState() != MatchmakingState::Idle;
		if (inMatchmakingNow != m_inMatchmaking)
		{
			m_inMatchmaking = inMatchmakingNow;
			m_searchingSection->setVisibility(m_inMatchmaking);
			// animate shifting the buttons under quickplay down by one slot when matchmaking
			const float baseRow = (m_quickplayButtonSize.y + m_quickplayButtonPadding);
			if (m_inMatchmaking)
			{
				m_arcadeButtonYTarget = baseRow * 3.2f;
				m_quickplayButtonsShifted = true;
				// reset spinner animation
				m_searchSpinnerHoverT = 0.f;
			}
			else
			{
				m_arcadeButtonYTarget = baseRow;
				m_quickplayButtonsShifted = false;
				// restore default quickplay appearance
				m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
				m_playButton->updateText(Localization::getWString(L"ui.play_mode.quickplay.title"));
			}
		}
		if (m_inMatchmaking)
		{
			std::wstring text = matchmaker.getMatchmakingFeedback();
			text += L"\n";
			int duration = (int)floor(matchmaker.getMatchmakingDuration());
			text += L"Time in Matchmaking: " + toReadableTimeW(duration);
			m_searching_text->setText(text);

			m_searchAnimtimer += dt;
			// keep internal color/hover animation only (no group rotation)

			// Quickplay button behavior while searching
			const bool hovered = m_playButton->isHovered();
			if (hovered)
			{
				// Hovering: revert to original yellow and show Stop searching
				m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
				m_playButton->updateText(Localization::getWString(L"ui.quickplay.stop_searching"));
			}
			else
			{
				// Not hovered
				m_playButton->setColor(Color(0x4CAF50, 1.0f), Color(0x2E7D32, 1.0f), UIPalette::V2::White);
				m_playButton->updateText(Localization::getInstance().getWString(L"ui.quickplay.searching"));
			}
		}
		else if (m_quickplayButtonsShifted)
		{
			// Safety: ensure layout restored if matchmaking stopped this frame without state change catching
			const float baseRow = (m_quickplayButtonSize.y + m_quickplayButtonPadding);
			m_arcadeButtonYTarget = baseRow;
			m_quickplayButtonsShifted = false;
			m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
			m_playButton->updateText(Localization::getWString(L"ui.play_mode.quickplay.title"));
		}

		// Animate arcade button row towards target Y every frame for smooth movement
		{
			float desired = m_arcadeButtonYTarget;
			m_arcadeButtonY = SmoothInterpolate(m_arcadeButtonY, desired, 8.f, dt);
			m_arcadeButton->setTranslation(float2(0.0f, m_arcadeButtonY));
		}

		// Update spinner behaviour to mimic lobby color picker hover around circle
		if (m_searchingSection && m_searchingSection->isVisible())
		{
			const size_t shardCount = m_searchSpinnerShards.size();
			if (shardCount > 0)
			{
				// advance hover t around circle
				m_searchSpinnerHoverT += dt * 1.5f; // rotation speed
				if (m_searchSpinnerHoverT > 1.f) m_searchSpinnerHoverT -= 1.f;
				const float activeIndexF = m_searchSpinnerHoverT * shardCount;

				for (size_t i = 0; i < shardCount; ++i)
				{
					SearchSpinnerShard& shard = m_searchSpinnerShards[i];
					// compute proximity to active hover index for soft selection
					float dist = fabsf((float)i - activeIndexF);
					// wrap-around distance on ring
					dist = (std::min)(dist, (float)shardCount - dist);
					bool isHovered = dist < 0.5f;

					// movement similar to lobby: lift when hovered/active
					const float desiredPos = isHovered ? (-2 * 60.f / 3 - 15.f) * 0.5f : 0.f; // scaled down
					shard.vel += (desiredPos - shard.pos) * dt * 250.f;
					shard.pos += shard.vel * dt;
					shard.vel = SmoothInterpolate(shard.vel, 0.f, 6.f, dt);
					if (shard.pos > 0.f) { shard.pos = 0.f; shard.vel = 0.f; }
					shard.partGroup->setScale(Saturate(Map(shard.pos, (-2 * 60.f / 3 - 15.f) * 0.5f, 0, 1.f, 0.8f)));
					shard.partGroup->setTranslation(shard.partGroup->getTranslation().x, shard.pos);

					// highlight fade
					shard.highlightOpacity = SmoothInterpolate(shard.highlightOpacity, isHovered ? 1.f : 0.f, 4.f, dt);
					shard.highlight->getFillBrush().setOpacity(shard.highlightOpacity);

					// brighten parts slightly when hovered
					float3 topCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Top).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
					shard.partTop->setSolidFillColor(Color(topCol, 1.f));
					float3 rightCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Right).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
					shard.partRight->setSolidFillColor(Color(rightCol, 1.f));
					float3 leftCol = Lerp(ShapeLib::Mineral::getPartColor(ShapeLib::Mineral::ColorType(i), ShapeLib::Mineral::PartType::Left).getRGB(), float3::One, shard.highlightOpacity * 0.3f);
					shard.partLeft->setSolidFillColor(Color(leftCol, 1.f));
				}
			}
		}
	}
}

void StartUI::refreshUI()
{
	float scale = getGlobalScale();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root->setTranslation(float2(screenSize.x * 0.5f, (screenSize.y * 0.5f + (m_buttonHeight + m_buttonPadding) * scale)));

	m_buttonTextFormat->setFontSize(m_buttonFontSize * scale);
	
	//Find biggest button and set all buttons to that size
	float2 buttonSize = float2(findLargestButtonWidth() + (m_buttonTextPadding * 2.0f * scale), m_buttonHeight * scale);


	float position = -((m_buttonHeight * scale * (float)NR_OF_BUTTONS + m_buttonPadding * scale * ((float)NR_OF_BUTTONS - 1.0f)) * 0.5f);
	m_playButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_playButton->setTranslation(float2(0.0f, position));
	m_playButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_playButton->setShadowOffset(m_buttonShadow * scale);
	m_playButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_arcadeButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_arcadeButton->setTranslation(float2(0.0f, position));
	m_arcadeButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_arcadeButton->setShadowOffset(m_buttonShadow * scale);
	m_arcadeButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_sandboxButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_sandboxButton->setTranslation(float2(0.0f, position));
	m_sandboxButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_sandboxButton->setShadowOffset(m_buttonShadow * scale);
	m_sandboxButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_howToPlayButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_howToPlayButton->setTranslation(float2(0.0f, position));
	m_howToPlayButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_howToPlayButton->setShadowOffset(m_buttonShadow * scale);
	m_howToPlayButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_settingsButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_settingsButton->setTranslation(float2(0.0f, position));
	m_settingsButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_settingsButton->setShadowOffset(m_buttonShadow * scale);
	m_settingsButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_creditsButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_creditsButton->setTranslation(float2(0.0f, position));
	m_creditsButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_creditsButton->setShadowOffset(m_buttonShadow * scale);
	m_creditsButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * scale;
	m_discordButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_discordButton->setTranslation(float2(0.0f, position));
	m_discordButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_discordButton->setShadowOffset(m_buttonShadow * scale);
	m_discordButton->init();

	position = position + (m_buttonHeight + m_buttonPadding) * 2.0f * scale;
	m_exitButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_exitButton->setTranslation(float2(0.0f, position));
	m_exitButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_exitButton->setShadowOffset(m_buttonShadow * scale);
	m_exitButton->init();
}

StartUI::StartUI() noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_searchingSection = std::make_shared<UIGroup>();
	m_root->addChild(m_searchingSection);
	m_searching_animGroup = std::make_shared<UIGroup>();
	m_root->addChild(m_searching_animGroup);

	m_buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_buttonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_playButton = std::make_shared<UIButton>();
	m_playButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.play_mode.quickplay.title"));
	m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_playButton->setControllerSelected(true);
	m_root->addChild(m_playButton);

	m_arcadeButton = std::make_shared<UIButton>();
	m_arcadeButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.start.arcade"));
	m_arcadeButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_searching_animGroup->addChild(m_arcadeButton);

	m_sandboxButton = std::make_shared<UIButton>();
	m_sandboxButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.play_mode.sandbox.title"));
	m_sandboxButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_searching_animGroup->addChild(m_sandboxButton);

	m_howToPlayButton = std::make_shared<UIButton>();
	m_howToPlayButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.start.how_to_play"));
	m_howToPlayButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_searching_animGroup->addChild(m_howToPlayButton);

	m_settingsButton = std::make_shared<UIButton>();
	m_settingsButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.settings"));
	m_settingsButton->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
	m_searching_animGroup->addChild(m_settingsButton);

	m_creditsButton = std::make_shared<UIButton>();
	m_creditsButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.credits.title"));
	m_creditsButton->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_searching_animGroup->addChild(m_creditsButton);

	m_discord = std::make_shared<SVGLoader>(UIPosition(), L"Discord-Symbol-White.svg");

	m_discordButton = std::make_shared<UIButton>();
	m_discordButton->setText(m_buttonTextFormat, L"Discord");
	m_discordButton->setColor(UIPalette::Button::Discord::Base, UIPalette::Button::Discord::Shadow, UIPalette::Button::Discord::Text);
	m_searching_animGroup->addChild(m_discordButton);

	m_exitButton = std::make_shared<UIButton>();
	m_exitButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.exit"));
	m_exitButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_searching_animGroup->addChild(m_exitButton);


	//set Hirachiry for controller navigation
	m_playButton->setNeighbour(UINode::down, m_sandboxButton);

	m_arcadeButton->setNeighbour(UINode::up, m_playButton);
	m_arcadeButton->setNeighbour(UINode::down, m_sandboxButton);

	m_sandboxButton->setNeighbour(UINode::up, m_arcadeButton);
	m_sandboxButton->setNeighbour(UINode::down, m_howToPlayButton);

	m_howToPlayButton->setNeighbour(UINode::up, m_sandboxButton);
	m_howToPlayButton->setNeighbour(UINode::down, m_settingsButton);

	m_settingsButton->setNeighbour(UINode::up, m_howToPlayButton);
	m_settingsButton->setNeighbour(UINode::down, m_creditsButton);

	m_creditsButton->setNeighbour(UINode::up, m_settingsButton);
	m_creditsButton->setNeighbour(UINode::down, m_discordButton);

	m_discordButton->setNeighbour(UINode::up, m_creditsButton);
	m_discordButton->setNeighbour(UINode::down, m_exitButton);

	m_exitButton->setNeighbour(UINode::up, m_creditsButton);

	//also calls refreshUI
	refreshUI();
}

void StartUI::update(float dt) {
	m_howToPlayButton->setVisibility(!Network::getInstance()->getLobbyManager().isConnectedToMatchLobby());
	m_playButton->updateInteraction(dt);
	m_arcadeButton->updateInteraction(dt);
	m_sandboxButton->updateInteraction(dt);
	m_howToPlayButton->updateInteraction(dt);
	m_settingsButton->updateInteraction(dt);
	m_creditsButton->updateInteraction(dt);
	m_discordButton->updateInteraction(dt);
	m_exitButton->updateInteraction(dt);
}

void StartUI::toggleSearch(bool search)
{
	m_searchingSection->setVisibility(search);
}

void StartUI::setPlayButtonText(std::wstring text)
{
	m_playButton->setText(m_buttonTextFormat, text);
}

void StartUI::stopMatchmakingIfActive()
{
	I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
	if (matchmaker.getMatchmakingState() != MatchmakingState::Idle)
		matchmaker.stopMatchmaking();
}

bool StartUI::playButtonPressed()
{
	bool pressed = false;
	if (m_playButton->isPressed() && m_playButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_playButton->setPressed(false);
	}
	else if (m_playButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_playButton->setPressed(true);
	}
	return pressed;
}

bool StartUI::arcadeButtonPressed()
{
	bool pressed = false;
	if (m_arcadeButton->isPressed() && m_arcadeButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_arcadeButton->setPressed(false);
	}
	else if (m_arcadeButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_arcadeButton->setPressed(true);
	}
	return pressed;
}

bool StartUI::sandboxButtonPressed()
{
	bool pressed = false;
	if (m_sandboxButton->isPressed() && m_sandboxButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_sandboxButton->setPressed(false);
	}
	else if (m_sandboxButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_sandboxButton->setPressed(true);
	}
	return pressed;
}

bool StartUI::settingsButtonPressed()
{
	bool pressed = false;
	if (m_settingsButton->isPressed() && m_settingsButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_settingsButton->setPressed(false);
	}
	else if (m_settingsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_settingsButton->setPressed(true);
	}
	return pressed;
}

bool StartUI::howToPlayButtonPressed()
{
	bool pressed = false;
	if (m_howToPlayButton->isPressed() && m_howToPlayButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_howToPlayButton->setPressed(false);
	}
	else if (m_howToPlayButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_howToPlayButton->setPressed(true);
	}
	return pressed;
}

bool StartUI::creditsButtonPressed()
{
	bool pressed = false;
	if (m_creditsButton->isPressed() && m_creditsButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_creditsButton->setPressed(false);
	}
	else if (m_creditsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_creditsButton->setPressed(true);
	}
	return pressed;
}

bool StartUI::discordButtonPressed()
{
	bool pressed = false;
	if (m_discordButton->isPressed() && m_discordButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_discordButton->setPressed(false);
	}
	else if (m_discordButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_discordButton->setPressed(true);
	}
	return pressed;
}

bool StartUI::exitButtonPressed()
{
	bool pressed = false;
	if (m_exitButton->isPressed() && m_exitButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_exitButton->setPressed(false);
	}
	else if (m_exitButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_exitButton->setPressed(true);
	}
	return pressed;
}

StartUIState::StartUIState() : StateItem("StartUIState")
{
	m_feedbackPopup = std::make_unique<ConfirmationPopup>(Localization::getWString(L"ui.start.feedback_prompt"), float2(500.f, 200.f));
	m_feedbackPopup->setVisibility(false);
	m_feedbackPopup->setIsRootParent(true);

	m_mineralMadnessLogo = std::make_unique<MineralMadnessLogo>();
	m_mineralMadnessLogo->toggleMainMenuPosition(true);
	m_mineralMadnessLogo->setIsRootParent();

	m_woodenSign = std::make_unique<WoodenSign>();
	m_woodenSign->setIsRootParent();

	m_startUI = std::make_unique<StartUI>();
	m_startUI->setIsRootParent();

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setIsRootParent();
	m_groupMatchmakingWidget->setBackButtonVisibility(false);


	if (!Network::getInstance()->m_steamConnected)
	{
		NotificationEvent disconnectedNotification;
		disconnectedNotification.title = Localization::getWString(L"ui.start.connection_lost_title");
		disconnectedNotification.message = Localization::getWString(L"ui.start.connection_lost");
		disconnectedNotification.type = NotificationEvent::NotificationType::Error;
		disconnectedNotification.dispatch();
	}
}

StartUIState::~StartUIState()
{

}

void StartUIState::init()
{
	CommonMenuFoundation::loadBackgroundImage(L"Background_Cave.png");
	if (Settings::getShowTutorialPrompt())
		push<TutorialUIState>();
}

void StartUIState::destruct()
{
	// Ensure matchmaking is stopped when leaving this state (e.g., quitting or navigating away)
	m_startUI->stopMatchmakingIfActive();
}

void StartUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);

	m_mineralMadnessLogo->update(dt);
	m_woodenSign->update(dt);

	if (!m_feedbackPopup->isVisible())
	{
		if (!m_groupMatchmakingWidget->checkMouseIntersection())
		{
			m_startUI->update(dt);
		}

		m_groupMatchmakingWidget->update(dt);
		
		//Play button
		if (m_startUI->playButtonPressed()) {
			if (Network::getInstance()->m_steamConnected) {
				// Start Quickplay matchmaking directly
				I_Matchmaking& matchmaker = Network::getInstance()->getLobbyManager().getMatchmaker();
				if (matchmaker.getMatchmakingState() == MatchmakingState::Idle)
				{
					MatchmakingFilterSettings filterSettings; // set only 8-player FFA
					filterSettings.m_gamemodeFilter.reset();
					filterSettings.m_gamemodeFilter.set((size_t)GameModeType::FFA8P, true);
					matchmaker.setFilterSettings(filterSettings);
					matchmaker.startMatchmaking();
					m_startUI->toggleSearch(true);
					//m_searchAnimtimer = 0.f;
					m_startUI->setPlayButtonText(Localization::getWString(L"ui.quickplay.stop_searching"));
				}
				else
				{
					matchmaker.stopMatchmaking();
					m_startUI->toggleSearch(false);
					m_startUI->setPlayButtonText(Localization::getWString(L"ui.play_mode.quickplay.title"));
				}
			}
			else
			{
				NotificationEvent disconnectedNotification;
				disconnectedNotification.title = Localization::getWString(L"ui.start.steam_not_connected_title");
				disconnectedNotification.message = Localization::getWString(L"ui.start.multiplayer_ununavailable");
				disconnectedNotification.type = NotificationEvent::NotificationType::Error;
				disconnectedNotification.dispatch();
			}
		}

		//Arcade button
		if (m_startUI->arcadeButtonPressed())
		{
			if (Network::getInstance()->m_steamConnected)
			{
				// Go to play mode selection
				StateItem::push<PlayModeUIState>();
				// ensure animation hidden when leaving quickplay flow
				m_startUI->toggleSearch(false);
				m_startUI->setPlayButtonText(Localization::getWString(L"ui.play_mode.quickplay.title"));
			}
			else
			{
				NotificationEvent disconnectedNotification;
				disconnectedNotification.title = Localization::getWString(L"ui.start.steam_not_connected_title");
				disconnectedNotification.message = Localization::getWString(L"ui.start.multiplayer_ununavailable");
				disconnectedNotification.type = NotificationEvent::NotificationType::Error;
				disconnectedNotification.dispatch();
			}
		}

		//Sandbox button
		if (m_startUI->sandboxButtonPressed()) {
			Network::getInstance()->getLobbyManager().createLobby_Sandbox();
		}

		//How to play button
		if (m_startUI->howToPlayButtonPressed()) {
			push<TutorialUIState>();
			//Network::getInstance()->getLobbyManager().createLobby_Tutorial();
		}

		//Settings button
		if (m_startUI->settingsButtonPressed()) {
			push<SettingsUIState>();
		}

		//Credits button
		if (m_startUI->creditsButtonPressed()) {
			push<CreditsUIState>();
		}

		if (m_startUI->discordButtonPressed()) {
			ShellExecute(NULL, TEXT("open"), TEXT("https://discord.gg/sZZy9ty7es"), NULL, NULL, 0);
		}

		//Exit button
		if (m_startUI->exitButtonPressed()) {
			if (Settings::getShowFeedbackPrompt())
				m_feedbackPopup->setVisibility(true);
			else
			{
				m_startUI->stopMatchmakingIfActive();
				pop_one(false);
			}
		}

		if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby())
		{
			push<LobbyV2UIState>();
		}
	}

	// On disconnect, show disconnect popup
	//if (/* is disconnected */) {
	//	disconnectedPopup->setText(L"Connection to server was lost.");
	//	disconnectedPopup->setTimeVisiable(3.0f);
	//}

	if (m_feedbackPopup->isYesButtonPressed()) {
		ShellExecute(NULL, TEXT("open"), TEXT("https://bit.ly/WMSFEEDBACK"), NULL, NULL, 0);
		Settings::setShowFeedbackPrompt(false);
		Settings::saveAllSettingsJson();
		pop_one(false);
	}
	else if (m_feedbackPopup->isNoButtonPressed()) {
		pop_one(false);
	}
	m_feedbackPopup->updateButtons(dt);
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_mineralMadnessLogo->render();
	m_woodenSign->render();

	//Buttons
	m_startUI->render();

	m_groupMatchmakingWidget->render();

	m_feedbackPopup->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void StartUIState::play()
{
	m_startUI->stopMatchmakingIfActive();
}

void StartUIState::pause()
{}

void StartUIState::restart()
{}
