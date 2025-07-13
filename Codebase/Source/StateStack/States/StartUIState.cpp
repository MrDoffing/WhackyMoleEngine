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
		m_playButton->setGamepadHover(true);
		m_sandboxButton->setGamepadHover(false);
		m_tutorialButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 1)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(true);
		m_tutorialButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 2)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_tutorialButton->setGamepadHover(true);
		m_settingsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 3)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_tutorialButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(true);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 4)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_tutorialButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(true);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 5)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_tutorialButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(true);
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
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 120.0f);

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
	m_test = std::make_shared<FancyText>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			50.0f,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"please",
		textStyle::Victory
	);

	UITest = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"MineralMadnessUIStart.png");


	m_root = std::make_shared<UIGroup>();
	m_root->setTranslation(screenSize.x / 2.f, screenSize.y / 2.f);
	m_root->setIsRootParent(true);

	float2 buttonSize = float2(445.0f, 60.0f);
	float2 buttonPos = float2(screenSize.x * 0.5f, (screenSize.y * 0.5f) - 175.0f);
	float buttonPadding = 30.0f;


	m_playButton = std::make_shared<UIButton>(GridPosition(buttonPos, buttonSize, HorAlign::Center, VerAlign::Top));
	m_playButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.start.play"));
	m_playButton->setColor(Color(0xF79617, 1.0f), Color(0xFB6B1D, 1.0f), UIPalette::White);
	m_playButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_playButton->setEdgeRoundess(15.0f);
	m_playButton->setShadowOffset(10.0f);
	m_playButton->init();

	float2 sandboxButtonPos = float2(buttonPos.x, buttonPos.y + buttonSize.y + buttonPadding);
	m_sandboxButton = std::make_shared<UIButton>(GridPosition(sandboxButtonPos, buttonSize, HorAlign::Center, VerAlign::Top));
	m_sandboxButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.start.sandbox"));
	m_sandboxButton->setColor(Color(0xF79617, 1.0f), Color(0xFB6B1D, 1.0f), UIPalette::White);
	m_sandboxButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_sandboxButton->setEdgeRoundess(15.0f);
	m_sandboxButton->setShadowOffset(10.0f);
	m_sandboxButton->init();

	float2 tutorialButtonPos = float2(buttonPos.x, sandboxButtonPos.y + buttonSize.y + buttonPadding);
	m_tutorialButton = std::make_shared<UIButton>(GridPosition(tutorialButtonPos, buttonSize, HorAlign::Center, VerAlign::Top));
	m_tutorialButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.start.how_to_play"));
	m_tutorialButton->setColor(Color(0xF79617, 1.0f), Color(0xFB6B1D, 1.0f), UIPalette::White);
	m_tutorialButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_tutorialButton->setEdgeRoundess(15.0f);
	m_tutorialButton->setShadowOffset(10.0f);
	m_tutorialButton->init();

	float2 settingsButtonPos = float2(buttonPos.x, tutorialButtonPos.y + buttonSize.y + buttonPadding);
	m_settingsButton = std::make_shared<UIButton>(GridPosition(settingsButtonPos, buttonSize, HorAlign::Center, VerAlign::Top));
	m_settingsButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.start.settings"));
	m_settingsButton->setColor(Color(0x2D71B7, 1.0f), Color(0x2B3C75, 1.0f), UIPalette::White);
	m_settingsButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_settingsButton->setEdgeRoundess(15.0f);
	m_settingsButton->setShadowOffset(10.0f);
	m_settingsButton->init();

	float2 creditsButtonPos = float2(buttonPos.x, settingsButtonPos.y + buttonSize.y + buttonPadding);
	m_creditsButton = std::make_shared<UIButton>(GridPosition(creditsButtonPos, buttonSize, HorAlign::Center, VerAlign::Top));
	m_creditsButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.credits.title"));
	m_creditsButton->setColor(Color(0x625565, 1.0f), Color(0x3E3546, 1.0f), UIPalette::White);
	m_creditsButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_creditsButton->setEdgeRoundess(15.0f);
	m_creditsButton->setShadowOffset(10.0f);
	m_creditsButton->init();

	float2 exitButtonPos = float2(buttonPos.x, creditsButtonPos.y + (buttonSize.y + buttonPadding) * 2.0f);
	m_exitButton = std::make_shared<UIButton>(GridPosition(exitButtonPos, buttonSize, HorAlign::Center, VerAlign::Top));
	m_exitButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.start.exit"));
	m_exitButton->setColor(Color(0xE83B3B, 1.0f), Color(0xAE2334, 1.0f), UIPalette::White);
	m_exitButton->setEdgeIndentation(0.f, 0.f, 0.f, 0.f);
	m_exitButton->setEdgeRoundess(15.0f);
	m_exitButton->setShadowOffset(10.0f);
	m_exitButton->init();

	//m_root->addChild(m_playButton);


	// Create buttons
	//m_playButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.play"), 10.0f);
	//m_sandboxButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y12, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.sandbox"), 10.0f);
	//m_settingsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y14, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.settings"), 10.0f);
	//m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y16, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.how_to_play"), 10.0f);
	//m_creditsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y18, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.credits.title"), 10.0f);
	//m_exitButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.exit"), 10.0f);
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
	disconnectedPopup = std::make_shared<Notification>(GridPosition(GRID_X::X1, GRID_Y::Y1, 200.0f, 100.0f, GRID_POSITION_TYPE::TOP_LEFT), Localization::getWString(L"ui.start.error"), Localization::getWString(L"ui.start.connection_lost"), 0.0f);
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
			if (Controls::controlPressed(Controls::DOWN) || GP::getInstance()->leftStickY() < -0.9f) {
				m_selectedButton = min(m_selectedButton + 1, 5);
				updateHover();
			}
			if (Controls::controlPressed(Controls::UP) || GP::getInstance()->leftStickY() > 0.9f) {
				m_selectedButton = max(m_selectedButton - 1, 0);
				updateHover();
			}
		}
		else
		{

		}

		//check if pressed
		if (m_playButton->isHovered() && Controls::controlPressed(Controls::CONFIRM)) {
			m_playButton->setPressed(true);
		}

		if (m_sandboxButton->isHovered() && Controls::controlPressed(Controls::CONFIRM)) {
			m_sandboxButton->setPressed(true);
		}

		if (m_tutorialButton->isHovered() && Controls::controlPressed(Controls::CONFIRM)) {
			m_tutorialButton->setPressed(true);
		}

		if (m_settingsButton->isHovered() && Controls::controlPressed(Controls::CONFIRM)) {
			m_settingsButton->setPressed(true);
		}

		if (m_creditsButton->isHovered() && Controls::controlPressed(Controls::CONFIRM)) {
			m_creditsButton->setPressed(true);
		}

		if (m_exitButton->isHovered() && Controls::controlPressed(Controls::CONFIRM)) {
			m_exitButton->setPressed(true);
		}



		if (m_playButton->isPressed()) {
			if (Network::getInstance()->m_steamConnected)
			{
				// For lobby
				push<PlayModeUIState>();
			}
			else
			{
				disconnectedPopup->setText(L"Steam not connected.");
				disconnectedPopup->setTimeVisiable(3.0f);
			}
		}

		if (m_sandboxButton->isPressed()) {
			m_loadSandbox = true;
		}

		if (m_tutorialButton->isPressed()) {
			push<ControlsUIState>();
		}

		if (m_settingsButton->isPressed()) {
			push<SettingsUIState>();
		}

		if (m_creditsButton->isPressed()) {
			push<CreditsUIState>();
		}

		if (m_exitButton->isPressed()) {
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
	}





	if (!m_feedbackPopup->isVisible() && !m_tutorialPopup->isVisible())
	{
		/*
		if (Controls::usingGamePad())
		{
			if (m_selectedButton == -1) {
				m_selectedButton = 0;
				updateHover();
			}
			if (GP::getInstance()->gamePadPressed(GamePadButton::D_DOWN)) {
				m_selectedButton = min(m_selectedButton + 1, 5);
				updateHover();
			}
			if (GP::getInstance()->gamePadPressed(GamePadButton::D_UP)) {
				m_selectedButton = max(m_selectedButton - 1, 0);
				updateHover();
			}
		}
		else
		{
			//m_playButton->setGamepadHover(false);
			//m_sandboxButton->setGamepadHover(false);
			m_settingsButton->setGamepadHover(false);
			m_controlsButton->setGamepadHover(false);
			m_creditsButton->setGamepadHover(false);
			m_exitButton->setGamepadHover(false);
		}
		*/

		/*
		bool playButtonClicked = false;
		if (Controls::usingGamePad() && m_selectedButton == 0)
		{
			if (GP::getInstance()->gamePadPressed(GamePadButton::A))
				m_playButton->setPressed(true);
			if (GP::getInstance()->gamePadReleased(GamePadButton::A))
			{
				m_playButton->setPressed(false);
				playButtonClicked = true;
			}
		}
		if (m_playButton->checkMouseIntersection() || playButtonClicked)
		{
			if (Network::getInstance()->m_steamConnected)
			{
				// For lobby
				push<PlayModeUIState>();
			}
			else
			{
				disconnectedPopup->setText(L"Steam not connected.");
				disconnectedPopup->setTimeVisiable(3.0f);
			}
		}*/

		/*
		if (Network::getInstance()->getLobbyManager().isConnectedToLobby()) {
			push<LobbyV2UIState>();
		}

		if (m_loadSandbox)
		{
			// For single player
			m_loadSandbox = false;

			// Setup sandbox lobby
			Network::getInstance()->getLobbyManager().createLobby_Sandbox();
		}

		bool sandboxButtonClicked = false;
		if (Controls::usingGamePad() && m_selectedButton == 1)
		{
			if (GP::getInstance()->gamePadPressed(GamePadButton::A))
				m_sandboxButton->setGamepadDown(true);
			if (GP::getInstance()->gamePadReleased(GamePadButton::A))
			{
				m_sandboxButton->setGamepadDown(false);
				sandboxButtonClicked = true;
			}
		}
		if (m_sandboxButton->checkMouseClick() || sandboxButtonClicked)
		{
			m_loadSandbox = true;
		}
		*/

		/*
		bool settingsButtonClicked = false;
		if (Controls::usingGamePad() && m_selectedButton == 2)
		{
			if (GP::getInstance()->gamePadPressed(GamePadButton::A))
				m_settingsButton->setGamepadDown(true);
			if (GP::getInstance()->gamePadReleased(GamePadButton::A))
			{
				m_settingsButton->setGamepadDown(false);
				settingsButtonClicked = true;
			}
		}
		if (m_settingsButton->checkMouseClick() || settingsButtonClicked)
		{
			push<SettingsUIState>();
		}

		bool controlsButtonClicked = false;
		if (Controls::usingGamePad() && m_selectedButton == 3)
		{
			if (GP::getInstance()->gamePadPressed(GamePadButton::A))
				m_controlsButton->setGamepadDown(true);
			if (GP::getInstance()->gamePadReleased(GamePadButton::A))
			{
				m_controlsButton->setGamepadDown(false);
				controlsButtonClicked = true;
			}
		}
		if (m_controlsButton->checkMouseClick() || controlsButtonClicked)
		{
			push<ControlsUIState>();
		}

		bool creditsButtonClicked = false;
		if (Controls::usingGamePad() && m_selectedButton == 4)
		{
			if (GP::getInstance()->gamePadPressed(GamePadButton::A))
				m_creditsButton->setGamepadDown(true);
			if (GP::getInstance()->gamePadReleased(GamePadButton::A))
			{
				m_creditsButton->setGamepadDown(false);
				creditsButtonClicked = true;
			}
		}
		if (m_creditsButton->checkMouseClick() || creditsButtonClicked)
		{
			push<CreditsUIState>();
		}
		*/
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
		/*
		bool exitButtonClicked = false;
		if (Controls::usingGamePad() && m_selectedButton == 5)
		{
			if (GP::getInstance()->gamePadPressed(GamePadButton::A))
				m_exitButton->setGamepadDown(true);
			if (GP::getInstance()->gamePadReleased(GamePadButton::A))
			{
				m_exitButton->setGamepadDown(false);
				exitButtonClicked = true;
			}
		}
		if (m_exitButton->checkMouseClick() || exitButtonClicked)
		{
			if (Settings::getShowFeedbackPrompt())
				m_feedbackPopup->setVisibility(true);
			else
				pop_one(false);
		}
		*/
	}
	
	disconnectedPopup->updateTimeVisiable((float)dt);
	// On disconnect, show disconnect popup
	//if (/* is disconnected */) {
	//	disconnectedPopup->setText(L"Connection to server was lost.");
	//	disconnectedPopup->setTimeVisiable(3.0f);
	//}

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

	//TEST
	//UITest->render();

	m_mineralMadness->render();

	//TEST
	m_test->render();

	m_playButton->render();
	m_sandboxButton->render();
	m_tutorialButton->render();
	m_settingsButton->render();
	m_creditsButton->render();
	//m_feedbackButton->render();
#if DEV_MODE
	m_testingStateButton->render();
	m_editorStateButton->render();
#endif
	m_exitButton->render();

	m_feedbackPopup->render();

	m_tutorialPopup->render();

	disconnectedPopup->render();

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
