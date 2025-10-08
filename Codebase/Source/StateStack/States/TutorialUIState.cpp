#include "pch.h"
#include "TutorialUIState.h"
#include "Gamepad.h"
#include "Network.h"
#include "Settings.h"
#include "Localization.h"

void TutorialUIState::updateTitleAnimation(double dt)
{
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

void TutorialUIState::updateTitleZoomIn()
{
	float scale = sqrt(m_startTimer / m_zoomDuration);
	m_fuse->setScale(scale);
	m_sparkleBomb->setScale(scale);
	m_sparkleM->setScale(scale);
	m_sparkleE->setScale(scale);
	m_mineralMadness->setScale(scale);
}

TutorialUIState::TutorialUIState() : StateItem("TutorialUIState")
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root = std::make_shared<UIGroup>();
	float2 rootStartPos = float2(screenSize.x * 0.5f, (screenSize.y * 0.5f));
	m_root->setTranslation(rootStartPos);
	m_root->setDynamicScaling(true);
	m_root->setIsRootParent(true);

	float scale = 1.2f;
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

	m_startText = std::make_shared<Text>(UIPosition(float2(0, 0), float2(500.f, 100.f), HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(UIFonts::GameUI::General, 30.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		Localization::getInstance().getWString(L"ui.main_menu.press_to_start")
	);
	m_startText->setOpacity(0.0f);
	m_startText->setTranslation(float2(0, 200.f));
	m_root->addChild(m_startText);
}

TutorialUIState::~TutorialUIState()
{
}

void TutorialUIState::init()
{
}

void TutorialUIState::destruct()
{
}

void TutorialUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);

	//updates animation and hover
	updateTitleAnimation(dt);

	m_startTimer += dt;

	if (m_startTimer <= m_zoomDuration)
		updateTitleZoomIn();
	else if (m_startTimer <= m_zoomDuration + m_textFadeInTime)
		m_startText->setOpacity(sqrt((m_startTimer - m_zoomDuration) / m_textFadeInTime));
	else
	{
		if (IO::checkMousePress() != IO::MouseButton(-1) ||
			IO::checkKeyPress() != DirectX::Keyboard::Keys(-1) ||
			GP::getInstance()->checkGamePadPress() != GamePadButton::EMPTY)
			Network::getInstance()->getLobbyManager().createLobby_Tutorial();
	}
}

void TutorialUIState::draw()
{
}

void TutorialUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_root->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void TutorialUIState::play()
{
	if (!Settings::getShowTutorialPrompt())
		pop_one(false);
}

void TutorialUIState::pause()
{
}

void TutorialUIState::restart()
{
}