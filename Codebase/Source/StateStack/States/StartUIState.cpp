#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"
#include "States.h"
#include "Network.h"
#include "Settings.h"
#include "Localization.h"
#include "_UIWidgets.h"

#define NOMINMAX
#include <windows.h>
#pragma comment(lib, "Shell32.lib")
#include <ShellAPI.h>

void StartUIState::updateHover()
{
	if (m_selectedButton == 0)
	{
		m_playButton->setHover(true);
		m_sandboxButton->setHover(false);
		m_tutorialButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 1)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(true);
		m_tutorialButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 2)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_tutorialButton->setHover(true);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 3)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_tutorialButton->setHover(false);
		m_settingsButton->setHover(true);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 4)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_tutorialButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(true);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 5)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(false);
		m_tutorialButton->setHover(false);
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(false);
		m_exitButton->setHover(true);
	}
}

void StartUIState::updateTitleAnimation(double dt)
{
	// Set position of all the objects
	D2D1_POINT_2F clientSize = D2D1::Point2F((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	D2D1_POINT_2F titleCenter = D2D1::Point2F(clientSize.x * 0.5f - 15.0f, clientSize.y * 0.5f - 175.0f);
	float scale = 0.8f;

	D2D1_POINT_2F FusePosition = D2D1::Point2F(titleCenter.x + (scale * 325.0f), titleCenter.y - (scale * 120.0f));
	D2D1_POINT_2F SparkleBombPosition = D2D1::Point2F(titleCenter.x + (scale * 225.0f), titleCenter.y - (scale * 90.0f));
	D2D1_POINT_2F SparkleEPosition = D2D1::Point2F(titleCenter.x + (scale * 105.0f), titleCenter.y + (scale * 140.0f));
	D2D1_POINT_2F SparkleMPosition = D2D1::Point2F(titleCenter.x - (scale * 350.0f), titleCenter.y - (scale * 120.0f));
	// Update animation of the objects
	m_titleAnimationTimer += (float)dt;
	float animationLoop = 2.f;
	float animationSpeed = 1.0f;
	float animation = Map(fmod(m_titleAnimationTimer, animationLoop), 0, animationLoop, 0, 1);

	// Set title animation
	float titleAnimation = animation * DirectX::XM_PI * 2.0f * animationSpeed;
	m_mineralMadness->setRotation(sin(titleAnimation) * 0.5f);

	// Set fuse animation
	int fuseAnimation = int(animation * 90.0f) % 360;
	m_fuse->setRotation((float)fuseAnimation);

	// Set sparkle animations
	float sparkleAnimation = animation * DirectX::XM_PI * 2.0f * animationSpeed;
	m_sparkleBomb->setRotation(-sin(sparkleAnimation) * 30.0f);
	m_sparkleM->setRotation(sin(sparkleAnimation) * 30.0f);
	m_sparkleE->setRotation(-sin(sparkleAnimation) * 30.0f);
}

StartUIState::StartUIState() : StateItem("StartUIState")
{
	// Create the most common formats we will use
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	float scale = 1.0f;
	float logoPadding = 10.0f;
	float2 logoSize = float2(836.0f, 300.0f) * scale;
	float2 logoPos = float2(screenSize.x * 0.5f, (logoSize.y * 0.5f) + logoPadding);

	//float2 logoPos(screenSize / 2 + float2(0, -screenSize.y / 4));
	m_mineralMadness = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), logoSize), L"MineralMadness.svg");
	m_mineralMadness->setTranslation(logoPos);
	m_mineralMadness->setIsRootParent();

	m_fuse = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(66.0f, 66.0f)), L"Fuse.svg");
	m_fuse->setTranslation(logoSize * 0.5f * float2(0.75f, -0.80f));
	m_sparkleBomb = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.5f), L"Sparkle.svg");
	m_sparkleBomb->setTranslation(logoSize * 0.5f * float2(0.50f, -0.70f));
	m_sparkleM = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.75f), L"Sparkle.svg");
	m_sparkleM->setTranslation(logoSize * 0.5f * float2(0.25f, 0.92f));
	m_sparkleE = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.65f), L"Sparkle.svg");
	m_sparkleE->setTranslation(logoSize * 0.5f * float2(-0.815f, -0.84f));

	m_mineralMadness->addChild(m_fuse);
	m_mineralMadness->addChild(m_sparkleBomb);
	m_mineralMadness->addChild(m_sparkleM);
	m_mineralMadness->addChild(m_sparkleE);


	//TEST
	UITest = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"MineralMadnessUIScoreboard.png");
	m_scoreboard = std::make_shared<ScoreboardUI>(8);
	m_scoreboard->createPlayerEntry(L"Abel", UIPalette::CarrotOrange.m_color, ExplosionToolType::Dynamite, MovementToolType::Grapple, MeleeToolType::Drill, 5, 31, 4214, 234);
	m_scoreboard->createPlayerEntry(L"Berry", UIPalette::V2::Blue.m_color, ExplosionToolType::MagneticBomb, MovementToolType::Jetpack, MeleeToolType::Pickaxe, 2, 200, 745, 12);
	m_scoreboard->createPlayerEntry(L"Cerry", UIPalette::V2::Green.m_color, ExplosionToolType::DetonableSticky, MovementToolType::RocketJump, MeleeToolType::Shovel, 1, 200, 12, 456);
	m_scoreboard->createPlayerEntry(L"David", UIPalette::V2::LightOrange.m_color, ExplosionToolType::RocketLauncher, MovementToolType::Grapple, MeleeToolType::Pickaxe, 50, 220, 586, 12);
	m_scoreboard->createPlayerEntry(L"Evverest", UIPalette::V2::ShardStatRed.m_color, ExplosionToolType::Dynamite, MovementToolType::Jetpack, MeleeToolType::Drill, 3400, 200, 586, 345);
	m_scoreboard->createPlayerEntry(L"Gerald", UIPalette::V2::DarkGreen.m_color, ExplosionToolType::MagneticBomb, MovementToolType::Grapple, MeleeToolType::Shovel, 60, 0, 586, 234);
	m_scoreboard->createPlayerEntry(L"Haraold", UIPalette::V2::GreenAlt.m_color, ExplosionToolType::RocketLauncher, MovementToolType::RocketJump, MeleeToolType::Shovel, 1, 2, 586, 865);
	m_scoreboard->createPlayerEntry(L"Ivan", UIPalette::V2::LightPurple.m_color, ExplosionToolType::DetonableSticky, MovementToolType::Jetpack, MeleeToolType::Drill, 0, 23, 586, 2);

	std::shared_ptr<TextFormat> buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	float2 buttonSize = float2(445.0f, 60.0f);
	float2 buttonStartPos = float2(screenSize.x * 0.5f, (screenSize.y * 0.5f) - 175.0f);
	float buttonPadding = 30.0f;
	float buttonShadow = 10.0f;
	float buttonRoundness = 15.0f;
	m_leftStickinUse = false;

	m_root = std::make_shared<UIGroup>();
	m_root->setIsRootParent(true);
	m_root->setTranslation(buttonStartPos);

	m_playButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_playButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.play"));
	m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_playButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_playButton->setEdgeRoundess(buttonRoundness);
	m_playButton->setShadowOffset(buttonShadow);
	m_playButton->init();
	m_root->addChild(m_playButton);

	float2 sandboxButtonPosTest = float2(0.0f, buttonSize.y + buttonPadding);
	m_sandboxButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_sandboxButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.sandbox"));
	m_sandboxButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_sandboxButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_sandboxButton->setEdgeRoundess(buttonRoundness);
	m_sandboxButton->setShadowOffset(buttonShadow);
	m_sandboxButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_sandboxButton->init();
	m_playButton->addChild(m_sandboxButton);

	m_tutorialButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_tutorialButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.how_to_play"));
	m_tutorialButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_tutorialButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_tutorialButton->setEdgeRoundess(buttonRoundness);
	m_tutorialButton->setShadowOffset(buttonShadow);
	m_tutorialButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_tutorialButton->init();
	m_sandboxButton->addChild(m_tutorialButton);

	m_settingsButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_settingsButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.settings"));
	m_settingsButton->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
	m_settingsButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_settingsButton->setEdgeRoundess(buttonRoundness);
	m_settingsButton->setShadowOffset(buttonShadow);
	m_settingsButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_settingsButton->init();
	m_tutorialButton->addChild(m_settingsButton);

	m_creditsButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_creditsButton->setText(buttonTextFormat, Localization::getWString(L"ui.credits.title"));
	m_creditsButton->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_creditsButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_creditsButton->setEdgeRoundess(buttonRoundness);
	m_creditsButton->setShadowOffset(buttonShadow);
	m_creditsButton->setTranslation(float2(0.0f, buttonSize.y + buttonPadding));
	m_creditsButton->init();
	m_settingsButton->addChild(m_creditsButton);

	m_exitButton = std::make_shared<UIButton>(GridPosition(float2(0.0f, 0.0f), buttonSize, HorAlign::Center, VerAlign::Top));
	m_exitButton->setText(buttonTextFormat, Localization::getWString(L"ui.start.exit"));
	m_exitButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_exitButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_exitButton->setEdgeRoundess(buttonRoundness);
	m_exitButton->setShadowOffset(buttonShadow);
	m_exitButton->setTranslation(float2(0.0f, (buttonSize.y + buttonPadding) * 2.0f));
	m_exitButton->init();
	m_creditsButton->addChild(m_exitButton);



	// Create buttons
	//m_feedbackButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"FEEDBACK", 10.0f);

	m_feedbackPopup = std::make_unique<ConfirmationPopup>(Localization::getWString(L"ui.start.feedback_prompt"));
	m_feedbackPopup->setTranslation(screenSize / 2.0f);
	m_feedbackPopup->setVisibility(false);

	m_tutorialPopup = std::make_unique<ConfirmationPopup>(Localization::getWString(L"ui.start.tutorial_prompt"), float2(500.f, 400.f));
	m_tutorialPopup->setTranslation(screenSize / 2.0f);

#if DEV_MODE
	m_testingStateButton = std::make_unique<Button>(GridPosition(float2::Zero, float2(300.0f, 45.0f), HorAlign::Center, VerAlign::Bottom), buttonTextFormat, Localization::getWString(L"ui.start.testing_state"), 10.0f);
	m_testingStateButton->setTranslation(screenSize.x * 0.5f, screenSize.y - 20.f);
	m_testingStateButton->setIsRootParent(true);
	m_editorStateButton = std::make_unique<Button>(GridPosition(float2::Zero, float2(300, 45), HorAlign::Left, VerAlign::Bottom), buttonTextFormat, Localization::getWString(L"ui.start.editor_state"), 10.0f);
	m_editorStateButton->setTranslation(20.f, screenSize.y - 20.f);
	m_editorStateButton->setIsRootParent(true);
#endif

	std::shared_ptr<TextFormat> dropDownTitleFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
	dropDownTitleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	std::shared_ptr<TextFormat> dropDownBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	dropDownBodyFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);


	if (!Network::getInstance()->m_steamConnected)
	{
		NotificationEvent disconnectedNotification;
		disconnectedNotification.title = Localization::getWString(L"ui.start.error");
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
}

void StartUIState::destruct()
{
}

void StartUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);

	//updates animation and hover
	updateTitleAnimation(dt);
	m_feedbackPopup->updateButtons(dt);
	m_tutorialPopup->updateButtons(dt);

	//if (Controls::controlPressed(Controls::PAUSE))

	if (!m_feedbackPopup->isVisible() && !m_tutorialPopup->isVisible())
	{
		m_playButton->updateInteraction(dt);
		m_sandboxButton->updateInteraction(dt);
		m_tutorialButton->updateInteraction(dt);
		m_settingsButton->updateInteraction(dt);
		m_creditsButton->updateInteraction(dt);
		m_exitButton->updateInteraction(dt);

		if (Controls::usingGamePad()) 
		{
			if (m_selectedButton == -1) {
				m_selectedButton = 0;
				updateHover();
			}
			if (GP::getInstance()->leftStickY() == 0.0f) {
				m_leftStickinUse = false;
			}
			if (Controls::controlPressed(Controls::DOWN) || (GP::getInstance()->leftStickY() < -0.5f && m_leftStickinUse == false)) {
				m_leftStickinUse = true;
				m_selectedButton = min(m_selectedButton + 1, 5);
				updateHover();
			}
			if (Controls::controlPressed(Controls::UP) || (GP::getInstance()->leftStickY() > 0.5f && m_leftStickinUse == false)) {
				m_leftStickinUse = true;
				m_selectedButton = max(m_selectedButton - 1, 0);
				updateHover();
			}
			if (GP::getInstance()->leftStickY() == 0.0f) {

			}
		}
		else
		{

		}

		//check if pressed
		if (m_playButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_playButton->setPressed(true);
		}

		if (m_sandboxButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_sandboxButton->setPressed(true);
		}

		if (m_tutorialButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_tutorialButton->setPressed(true);
		}

		if (m_settingsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_settingsButton->setPressed(true);
		}

		if (m_creditsButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_creditsButton->setPressed(true);
		}

		if (m_exitButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
			m_exitButton->setPressed(true);
		}



		if (m_playButton->isPressed() && m_playButton->checkPlayingAnimation() == false) {
			m_playButton->setPressed(false);
			if (Network::getInstance()->m_steamConnected)
			{
				// For lobby
				push<PlayModeUIState>();
			}
			else
			{
				NotificationEvent disconnectedNotification;
				disconnectedNotification.title = Localization::getWString(L"ui.start.error");
				disconnectedNotification.message = L"Steam not connected.";
				disconnectedNotification.type = NotificationEvent::NotificationType::Error;
				disconnectedNotification.dispatch();
			}
		}

		if (m_sandboxButton->isPressed()) {
			m_sandboxButton->setPressed(false);
			m_loadSandbox = true;
		}

		if (m_tutorialButton->isPressed()) {
			m_tutorialButton->setPressed(false);
			push<ControlsUIState>();
		}

		if (m_settingsButton->isPressed() && m_settingsButton->checkPlayingAnimation() == false) {
			m_settingsButton->setPressed(false);
			push<SettingsUIState>();
		}

		if (m_creditsButton->isPressed()) {
			m_creditsButton->setPressed(false);
			push<CreditsUIState>();
		}

		if (m_exitButton->isPressed()) {
			m_exitButton->setPressed(false);
			if (Settings::getShowFeedbackPrompt())
				m_feedbackPopup->setVisibility(true);
			else
				pop_one(false);
		}


		if (Network::getInstance()->getLobbyManager().isConnectedToLobby()) {
			push<LobbyV2UIState>();
		}

		if (m_loadSandbox)
		{
			m_loadSandbox = false;
			Network::getInstance()->getLobbyManager().createLobby_Sandbox();
		}

		/*if (m_feedbackButton->checkMouseClick())
		{
		ShellExecute(NULL, TEXT("open"), TEXT("https://forms.gle/1uMeBqQqf6uZNJTM7"), NULL, NULL, 0);
		}*/

		#if DEV_MODE
		if (m_testingStateButton->checkMouseClick())
		{
			push<TestingState>();
		}
		if (m_editorStateButton->checkMouseClick())
		{
			StartEditorEvent event;
			event.dispatch();
		}
		#endif
	}

	if (m_feedbackPopup->isYesButtonPressed())
	{
		ShellExecute(NULL, TEXT("open"), TEXT("https://www.youtube.com/watch?v=dQw4w9WgXcQ"), NULL, NULL, 0);
		pop_one(false);
	}
	else if (m_feedbackPopup->isNoButtonPressed())
	{
		pop_one(false);
	}

	if (m_tutorialPopup->isYesButtonPressed())
	{
		Network::getInstance()->getLobbyManager().createLobby_Tutorial();
	}
	else if (m_tutorialPopup->isNoButtonPressed())
	{
		m_tutorialPopup->setVisibility(false);
		Settings::setShowTutorialPrompt(false);
		Settings::saveAllSettingsJson();
	}
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_mineralMadness->render();

	//Buttons
	m_root->render();

	//TEST
	//UITest->render();
	m_scoreboard->render();

#if DEV_MODE
	m_testingStateButton->render();
	m_editorStateButton->render();
#endif

	m_feedbackPopup->render();

	m_tutorialPopup->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void StartUIState::play()
{
	m_tutorialPopup->setVisibility(Settings::getShowTutorialPrompt());
}

void StartUIState::pause()
{
}

void StartUIState::restart()
{
}
