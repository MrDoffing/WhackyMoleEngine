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
		m_settingsButton->setGamepadHover(false);
		m_controlsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 1)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(true);
		m_settingsButton->setGamepadHover(false);
		m_controlsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 2)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(true);
		m_controlsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 3)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(false);
		m_controlsButton->setGamepadHover(true);
		m_creditsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 4)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(false);
		m_controlsButton->setGamepadHover(false);
		m_creditsButton->setGamepadHover(true);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 5)
	{
		m_playButton->setGamepadHover(false);
		m_sandboxButton->setGamepadHover(false);
		m_settingsButton->setGamepadHover(false);
		m_controlsButton->setGamepadHover(false);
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

	float scale = 0.8f;
	float2 logoPos(screenSize / 2 + float2(0, -screenSize.y / 4));
	float2 logoSize = float2(836.0f, 300.0f) * scale;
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


	// Create buttons
	m_playButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.play"), 10.0f);
	m_sandboxButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y12, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.sandbox"), 10.0f);
	m_settingsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y14, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.settings"), 10.0f);
	m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y16, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.how_to_play"), 10.0f);
	m_creditsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y18, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.credits.title"), 10.0f);
	m_exitButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, Localization::getWString(L"ui.start.exit"), 10.0f);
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

	m_feedbackPopup->updateButtons(dt);
	m_tutorialPopup->updateButtons(dt);

	if (!m_feedbackPopup->isVisible() && !m_tutorialPopup->isVisible())
	{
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
			m_playButton->setGamepadHover(false);
			m_sandboxButton->setGamepadHover(false);
			m_settingsButton->setGamepadHover(false);
			m_controlsButton->setGamepadHover(false);
			m_creditsButton->setGamepadHover(false);
			m_exitButton->setGamepadHover(false);
		}

		bool playButtonClicked = false;
		if (Controls::usingGamePad() && m_selectedButton == 0)
		{
			if (GP::getInstance()->gamePadPressed(GamePadButton::A))
				m_playButton->setGamepadDown(true);
			if (GP::getInstance()->gamePadReleased(GamePadButton::A))
			{
				m_playButton->setGamepadDown(false);
				playButtonClicked = true;
			}
		}
		if (m_playButton->checkMouseClick() || playButtonClicked)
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
		}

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

	// Title animation
	updateTitleAnimation(dt);
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	//m_mineralMadness->render();

	//TEST
	m_test->render();

	//m_playButton->render();
	//m_sandboxButton->render();
	//m_settingsButton->render();
	//m_controlsButton->render();
	//m_creditsButton->render();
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
