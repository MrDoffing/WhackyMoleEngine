#include "pch.h"
#include "TutorialUIState.h"
#include "Gamepad.h"
#include "Network.h"
#include "Settings.h"
#include "Localization.h"

TutorialUIState::TutorialUIState() : StateItem("TutorialUIState")
{
	m_mineralMadnessLogo = std::make_unique<MineralMadnessLogo>();
	m_mineralMadnessLogo->setLocalScale(1.5f);
	m_mineralMadnessLogo->setIsRootParent();

	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_root = std::make_shared<UIGroup>();
	float2 rootStartPos = float2(screenSize.x * 0.5f, (screenSize.y * 0.5f));
	m_root->setTranslation(rootStartPos);
	m_root->setDynamicScaling(true);
	m_root->setIsRootParent(true);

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
	CommonMenuFoundation::loadBackgroundImage(L"Background_Blur.png");
}

void TutorialUIState::destruct()
{
}

void TutorialUIState::update(float dt)
{
	CommonMenuFoundation::update(dt);

	//updates animation and hover
	m_mineralMadnessLogo->update(dt);
	m_mineralMadnessLogo->updateTitleZoomIn(dt);

	m_startTimer += dt;

	if (m_mineralMadnessLogo->isZoomAnimationFinished()) {
		if (m_startTimer <= m_zoomDuration + m_textFadeInTime) {
			m_startText->setOpacity(sqrt((m_startTimer - m_zoomDuration) / m_textFadeInTime));
		}
		else {
			if (IO::checkMousePress() != IO::MouseButton(-1) || IO::checkKeyPress() != DirectX::Keyboard::Keys(-1) || GP::getInstance()->checkGamePadPress() != GamePadButton::EMPTY) {
				Network::getInstance()->getLobbyManager().createLobby_Tutorial();
			}
		}
	}
}

void TutorialUIState::draw()
{
}

void TutorialUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_mineralMadnessLogo->render();
	m_root->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void TutorialUIState::play()
{
	//if (!Settings::getShowTutorialPrompt())
		//pop_one(false);
}

void TutorialUIState::pause()
{
}

void TutorialUIState::restart()
{
}