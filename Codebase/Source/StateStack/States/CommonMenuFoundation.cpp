#include "pch.h"
#include "CommonMenuFoundation.h"
#include "Controls.h"
#include "Network.h"

CommonMenuFoundation::CommonMenuFoundation()
{
	const float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_background = std::make_unique<Image>(UIPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Background_Cave.png");
	//m_background = std::make_unique<Image>(UIPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"Background_Blur.png");

	std::string gameVersion = "v" + std::string(GAME_VERSION);
	m_version = std::make_unique<Text>(UIPosition(float2(), float2(100.f, 25.f), HorAlign::Right, VerAlign::Top), UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT::DWRITE_TEXT_ALIGNMENT_TRAILING), str2wstr(gameVersion));
	m_version->setTranslation(clientSize.x - 20.f, 20.f);
	m_version->setIsRootParent();
}

void CommonMenuFoundation::loadBackgroundImage(std::wstring imageFile)
{
	m_background->load(imageFile);
}

void CommonMenuFoundation::update(float dt)
{
	if (GP::getInstance()->checkGamePadPress() != GamePadButton::EMPTY)
		Controls::setUsingGamePad(true);

	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	float2 backgroundSize = float2(x, y) * 1.2f;

	float2 mousePos = float2((float)IO::get()->getMouseCoordinates().x, (float)IO::get()->getMouseCoordinates().y);
	float2 normMouseOffsetToCenter = float2(0.5f, 0.5f) - (mousePos / clientSize);

	const float backgroundPanningScale = 0.01f;
	m_background->setUIPosition(UIPosition(float2(0, 0), float2(x, y)));
	m_background->setScale(float2(1.f) * (1.f + backgroundPanningScale));
	m_background->setTranslation(clientSize / 2);
	m_background->move(normMouseOffsetToCenter * clientSize * backgroundPanningScale);
}

void CommonMenuFoundation::drawUI_background()
{
	// General solution to not draw menu background when in game, for example in settings. 
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	if (lobbyCom.getLobbyState() != LobbyState::InGame) {
		m_background->render();
		m_version->render();
	}
}

void CommonMenuFoundation::drawUI_cursor()
{
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE && !Controls::usingGamePad())
		m_mouse.render();
}
