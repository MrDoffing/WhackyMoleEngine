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

void StartUI::updateHover()
{
	//We technically only need to set the negihbouring buttons to false, not all of them
	if (m_selectedButton == 0)
	{
		m_playButton->setHover(true);
		m_sandboxButton->setHover(false);
	}
	else if (m_selectedButton == 1)
	{
		m_playButton->setHover(false);
		m_sandboxButton->setHover(true);
		m_howToPlayButton->setHover(false);
	}
	else if (m_selectedButton == 2)
	{
		m_sandboxButton->setHover(false);
		m_howToPlayButton->setHover(true);
		m_settingsButton->setHover(false);
	}
	else if (m_selectedButton == 3)
	{
		m_howToPlayButton->setHover(false);
		m_settingsButton->setHover(true);
		m_creditsButton->setHover(false);
	}
	else if (m_selectedButton == 4)
	{
		m_settingsButton->setHover(false);
		m_creditsButton->setHover(true);
		m_exitButton->setHover(false);
	}
	else if (m_selectedButton == 5)
	{
		m_creditsButton->setHover(false);
		m_exitButton->setHover(true);
	}
}

void StartUI::refreshUI()
{
	float scale = getGlobalScale();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root->setTranslation(screenSize * 0.5f);

	m_buttonTextFormat->setFontSize(m_buttonFontSize * scale);

	float position = -((m_buttonSize.y * scale * NR_OF_BUTTONS + m_buttonPadding * scale * (NR_OF_BUTTONS - 1)) * 0.5f);
	m_playButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_buttonSize * scale, HorAlign::Center, VerAlign::Top));
	m_playButton->setTranslation(float2(0.0f, position));
	m_playButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_playButton->setShadowOffset(m_buttonShadow * scale);
	m_playButton->init();

	position = position + (m_buttonSize.y + m_buttonPadding) * scale;
	m_sandboxButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_buttonSize * scale, HorAlign::Center, VerAlign::Top));
	m_sandboxButton->setTranslation(float2(0.0f, position));
	m_sandboxButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_sandboxButton->setShadowOffset(m_buttonShadow * scale);
	m_sandboxButton->init();

	position = position + (m_buttonSize.y + m_buttonPadding) * scale;
	m_howToPlayButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_buttonSize * scale, HorAlign::Center, VerAlign::Top));
	m_howToPlayButton->setTranslation(float2(0.0f, position));
	m_howToPlayButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_howToPlayButton->setShadowOffset(m_buttonShadow * scale);
	m_howToPlayButton->init();

	position = position + (m_buttonSize.y + m_buttonPadding) * scale;
	m_settingsButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_buttonSize * scale, HorAlign::Center, VerAlign::Top));
	m_settingsButton->setTranslation(float2(0.0f, position));
	m_settingsButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_settingsButton->setShadowOffset(m_buttonShadow * scale);
	m_settingsButton->init();

	position = position + (m_buttonSize.y + m_buttonPadding) * scale;
	m_creditsButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_buttonSize * scale, HorAlign::Center, VerAlign::Top));
	m_creditsButton->setTranslation(float2(0.0f, position));
	m_creditsButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_creditsButton->setShadowOffset(m_buttonShadow * scale);
	m_creditsButton->init();

	position = position + (m_buttonSize.y + m_buttonPadding) * scale;
	m_exitButton->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_buttonSize * scale, HorAlign::Center, VerAlign::Top));
	m_exitButton->setTranslation(float2(0.0f, position));
	m_exitButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_exitButton->setShadowOffset(m_buttonShadow * scale);
	m_exitButton->init();
}

StartUI::StartUI() noexcept
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);

	m_buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, m_buttonFontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_playButton = std::make_shared<UIButton>();
	m_playButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.start.play"));
	m_playButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_root->addChild(m_playButton);

	m_sandboxButton = std::make_shared<UIButton>();
	m_sandboxButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.play_mode.sandbox.title"));
	m_sandboxButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_root->addChild(m_sandboxButton);

	m_howToPlayButton = std::make_shared<UIButton>();
	m_howToPlayButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.start.how_to_play"));
	m_howToPlayButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_root->addChild(m_howToPlayButton);

	m_settingsButton = std::make_shared<UIButton>();
	m_settingsButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.settings"));
	m_settingsButton->setColor(UIPalette::Button::Settings::Base, UIPalette::Button::Settings::Shadow, UIPalette::Button::Settings::Text);
	m_root->addChild(m_settingsButton);

	m_creditsButton = std::make_shared<UIButton>();
	m_creditsButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.credits.title"));
	m_creditsButton->setColor(UIPalette::Button::Miscellaneous::Base, UIPalette::Button::Miscellaneous::Shadow, UIPalette::Button::Miscellaneous::Text);
	m_root->addChild(m_creditsButton);

	m_exitButton = std::make_shared<UIButton>();
	m_exitButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.exit"));
	m_exitButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_root->addChild(m_exitButton);

	//also calls refreshUI
	refreshUI();
}

void StartUI::update(float dt) {
	m_playButton->updateInteraction(dt);
	m_sandboxButton->updateInteraction(dt);
	m_howToPlayButton->updateInteraction(dt);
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
			m_stickInUse = false;
		}
		if (Controls::controlPressed(Controls::DOWN) || (GP::getInstance()->leftStickY() < -0.5f && m_stickInUse == false)) {
			m_stickInUse = true;
			m_selectedButton = min(m_selectedButton + 1, 5);
			updateHover();
		}
		if (Controls::controlPressed(Controls::UP) || (GP::getInstance()->leftStickY() > 0.5f && m_stickInUse == false)) {
			m_stickInUse = true;
			m_selectedButton = max(m_selectedButton - 1, 0);
			updateHover();
		}
	}

	//check if pressed
	if (m_playButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_playButton->setPressed(true);
	}

	if (m_sandboxButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_sandboxButton->setPressed(true);
	}

	if (m_howToPlayButton->isHovered() && Controls::controlReleased(Controls::CONFIRM)) {
		m_howToPlayButton->setPressed(true);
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
}

bool StartUI::playButtonPressed()
{
	bool pressed = false;
	if (m_playButton->isPressed() && m_playButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_playButton->setPressed(false);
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
	return false;
}

bool StartUI::settingsButtonPressed()
{
	bool pressed = false;
	if (m_settingsButton->isPressed() && m_settingsButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_settingsButton->setPressed(false);
	}
	return false;
}

bool StartUI::howToPlayButtonPressed()
{
	bool pressed = false;
	if (m_howToPlayButton->isPressed() && m_howToPlayButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_howToPlayButton->setPressed(false);
	}
	return false;
}

bool StartUI::creditsButtonPressed()
{
	bool pressed = false;
	if (m_creditsButton->isPressed() && m_creditsButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_creditsButton->setPressed(false);
	}
	return false;
}

bool StartUI::exitButtonPressed()
{
	bool pressed = false;
	if (m_exitButton->isPressed() && m_exitButton->checkPlayingAnimation() == false) {
		pressed = true;
		m_exitButton->setPressed(false);
	}
	return false;
}

void StartUIState::updateTitleAnimation(float dt)
{
	// Update animation of the objects
	m_titleAnimationTimer += dt;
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

void StartUIState::updateMessageboardAnimation(float dt)
{
	float animationLoop = 2.f;
	m_messageAnimationTimer += dt;
	m_messageAnimationSpeed -= dt * m_messageClickAnimationSpeed;

	if (Controls::controlReleased(Controls::CONFIRM) && m_message->checkMouseIntersection()) {
		m_messageAnimationSpeed += 10.0f;
		m_messageClickAnimationSpeed += 0.75f;
		m_messageboardHit.play();
	}

	if (m_messageAnimationSpeed <= 2.0f || (IO::mouseReleased(IO::MouseButton::RIGHT) && m_message->checkMouseIntersection())) {
		m_messageAnimationSpeed = 2.0f;
		m_messageClickAnimationSpeed = 2.0f;
	}

	float animation = Map(fmod(m_messageAnimationTimer, animationLoop), 0, animationLoop, 0, 1);
	float signAnimation = animation * DirectX::XM_PI * 4.0f;// *m_messageClickAnimationSpeed;
	m_plank->setRotation(sin(signAnimation) * m_messageAnimationSpeed);
}

StartUIState::StartUIState() : StateItem("StartUIState")
{
	// Create the most common formats we will use
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root = std::make_shared<UIGroup>();
	m_root->setIsRootParent(true);


	float scale = 0.8f;
	float logoPadding = 50.0f;
	float2 logoSize = float2(836.0f, 300.0f) * scale;
	//float2 logoPos = float2(screenSize.x * 0.5f, (logoSize.y * 0.5f) + logoPadding);

	//float2 logoPos(screenSize / 2 + float2(0, -screenSize.y / 3.5));

	m_mineralMadness = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), logoSize, HorAlign::Center, VerAlign::Center), L"MineralMadness.svg");
	m_root->addChild(m_mineralMadness);
	//m_mineralMadness->setIsRootParent();

	m_fuse = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), float2(44.0f, 44.0f), HorAlign::Center, VerAlign::Center), L"Fuse.svg");
	m_fuse->setTranslation(logoSize * 0.5f * float2(0.85f, -0.70f));
	m_sparkleBomb = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.5f, HorAlign::Center, VerAlign::Center), L"Sparkle.svg");
	m_sparkleBomb->setTranslation(logoSize * 0.5f * float2(0.50f, -0.70f));
	m_sparkleM = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.75f, HorAlign::Center, VerAlign::Center), L"Sparkle.svg");
	m_sparkleM->setTranslation(logoSize * 0.5f * float2(0.25f, 0.92f));
	m_sparkleE = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.65f, HorAlign::Center, VerAlign::Center), L"Sparkle.svg");
	m_sparkleE->setTranslation(logoSize * 0.5f * float2(-0.925f, -0.84f));

	m_mineralMadness->addChild(m_fuse);
	m_mineralMadness->addChild(m_sparkleBomb);
	m_mineralMadness->addChild(m_sparkleM);
	m_mineralMadness->addChild(m_sparkleE);

	float2 logoPos = float2(0.0f - logoPadding * 0.5f, -(logoSize.y * 0.5f) - logoPadding);
	m_mineralMadness->setTranslation(logoPos);

	//TEST
	UITest = std::make_unique<Image>(UIPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"MineralMadnessGroup1.png");
	//TEST

	std::shared_ptr<TextFormat> buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	float2 buttonStartPos = float2(screenSize.x * 0.5f, (screenSize.y * 0.5f) - 175.0f);
	m_root->setTranslation(buttonStartPos);

	//Messageboard
	float messageboardSize = 0.75f;
	float2 plankSize = float2(503.0f, 160.4f) * messageboardSize;
	float2 poleSize = float2(69.6f, 333.4f) * messageboardSize;
	float2 screwSize = float2(20.2f, 20.2f) * messageboardSize;
	float messagePadding = 30.0f * messageboardSize;
	float2 messageSize = float2(plankSize.x - messagePadding, plankSize.y - messagePadding) * messageboardSize;
	m_plank = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), plankSize, HorAlign::Center, VerAlign::Center), L"Sign_Plank.svg");
	m_pole = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), poleSize, HorAlign::Center, VerAlign::Center), L"Sign_Pole.svg");
	m_screw = std::make_shared<SVGLoader>(UIPosition(float2(0, 0), screwSize, HorAlign::Center, VerAlign::Center), L"Sign_Screw.svg");
	m_message = std::make_shared<Text>(
		UIPosition(float2(0, 0), messageSize, HorAlign::Center, VerAlign::Center), 
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 50.0f * messageboardSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.start.messageBoard")
	);
	m_message->setText(Localization::getInstance().getWString(L"ui.main_menu.more_fun_with_friends"));
	m_message->setColor(UIPalette::Button::Standard::Text);
	m_messageboardHit.setSound("messageboardHit");

	m_pole->setIsRootParent();
	m_pole->addChild(m_plank);
	m_pole->addChild(m_screw);
	m_plank->addChild(m_message);
	m_plank->setTranslation(float2(0, -poleSize.y * 0.15f));
	m_screw->setTranslation(float2(0, -(poleSize.y * 0.15f)));// -(plankSize.y * 0.37f)));
	m_pole->setTranslation(float2(screenSize.x * 0.88f, screenSize.y - (poleSize.y *0.5f)));

	//Discord logo - positioned at editor state button location
	float discordScale = 0.75f;
	float2 discordSize = float2(126.6f * discordScale, 96.0f * discordScale);
	m_discord = std::make_shared<SVGLoader>(UIPosition(float2(50, 0), discordSize, HorAlign::Left, VerAlign::Bottom), L"Discord-Symbol-White.svg");
	m_discord->setIsRootParent();

	float2 discordPos = float2(20.f + 40.f - (discordSize.x * 0.5f), screenSize.y - 20.f - (discordSize.y * 0.5f)); // Center within the 80x80 button
	m_discord->setTranslation(discordPos);

	//Discord button (no text) - positioned at editor state button location
	m_discordButton = std::make_unique<Button>(UIPosition(float2(50, 0), discordSize * 1.5f, HorAlign::Left, VerAlign::Bottom), buttonTextFormat, L"", 10.0f);
	m_discordButton->setTranslation(discordPos.x - (discordSize.x * 0.16f), discordPos.y + (discordSize.y * 0.16f));
	m_discordButton->setIsRootParent(true);

	// Create buttons
	//m_feedbackButton = std::make_unique<Button>(UIPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"FEEDBACK", 10.0f);

	m_feedbackPopup = std::make_unique<ConfirmationPopup>(Localization::getWString(L"ui.start.feedback_prompt"), float2(500.f, 200.f));
	m_feedbackPopup->setVisibility(false);

	m_startUI = std::make_unique<StartUI>();
	//m_startUI->setTranslation(float2(screenSize * 0.5f));
	m_startUI->setIsRootParent();

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setIsRootParent();



#if DEV_MODE
	//m_testingStateButton = std::make_unique<Button>(UIPosition(float2::Zero, float2(300.0f, 45.0f), HorAlign::Center, VerAlign::Bottom), buttonTextFormat, L"Testing state", 10.0f);
	//m_testingStateButton->setTranslation(screenSize.x * 0.5f, screenSize.y - 20.f);
	//m_testingStateButton->setIsRootParent(true);
	//m_editorStateButton = std::make_unique<Button>(UIPosition(float2::Zero, float2(300, 45), HorAlign::Left, VerAlign::Bottom), buttonTextFormat, L"Editor state", 10.0f);
	//m_editorStateButton->setTranslation(20.f, screenSize.y - 20.f);
	//m_editorStateButton->setIsRootParent(true);
#endif

	std::shared_ptr<TextFormat> dropDownTitleFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
	dropDownTitleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	std::shared_ptr<TextFormat> dropDownBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 18.0f);
	dropDownBodyFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);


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
	if (Settings::getShowTutorialPrompt())
		push<TutorialUIState>();
}

void StartUIState::destruct()
{
}

void StartUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);

	//updates animation and hover
	updateTitleAnimation(dt);
	updateMessageboardAnimation(dt);

	//if (Controls::controlPressed(Controls::PAUSE))

	if (!m_feedbackPopup->isVisible())
	{
		if (!m_groupMatchmakingWidget->checkMouseIntersection())
		{
			m_startUI->update(dt);
		}

		m_groupMatchmakingWidget->update(dt);

		if (m_startUI->playButtonPressed()) {
			if (Network::getInstance()->m_steamConnected) {
				// For lobby
				push<PlayModeUIState>();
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

		if (m_startUI->sandboxButtonPressed()) {
			Network::getInstance()->getLobbyManager().createLobby_Sandbox();
		}

		if (m_startUI->howToPlayButtonPressed()) {
			push<ControlsUIState>();
		}

		if (m_startUI->settingsButtonPressed()) {
			push<SettingsUIState>();
		}

		if (m_startUI->creditsButtonPressed()) {
			push<CreditsUIState>();
		}

		if (m_startUI->exitButtonPressed()) {
			if (Settings::getShowFeedbackPrompt())
				m_feedbackPopup->setVisibility(true);
			else
				pop_one(false);
		}

		if (Network::getInstance()->getLobbyManager().isReadyToDisplayLobby()) {
			push<LobbyV2UIState>();
		}

		if (m_discordButton->checkMouseClick())
		{
			ShellExecute(NULL, TEXT("open"), TEXT("https://discord.gg/sZZy9ty7es"), NULL, NULL, 0);
		}
	}

	if (m_feedbackPopup->isYesButtonPressed())
	{
		ShellExecute(NULL, TEXT("open"), TEXT("https://bit.ly/WMSFEEDBACK"), NULL, NULL, 0);
		Settings::setShowFeedbackPrompt(false);
		Settings::saveAllSettingsJson();
		pop_one(false);
	}
	else if (m_feedbackPopup->isNoButtonPressed())
	{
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

	//m_mineralMadness->render();

	//Buttons
	m_root->render();
	m_startUI->render();
	m_pole->render();

	//TEST
	//UITest->render();

#if DEV_MODE
	//m_testingStateButton->render();
	//m_editorStateButton->render();
#endif
	m_discordButton->render();
	m_discord->render();

	m_groupMatchmakingWidget->render();

	m_feedbackPopup->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void StartUIState::play()
{
}

void StartUIState::pause()
{
}

void StartUIState::restart()
{
}
