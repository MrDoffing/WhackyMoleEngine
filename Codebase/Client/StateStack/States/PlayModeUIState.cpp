#include "pch.h"
#include "PlayModeUIState.h"
#include "States.h"
#include "GamePadHandler.h"
#include "Client.h"

PlayModeUIState::PlayModeUIState() : StateItem("PlayModeUIState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
	descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> smallDescriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.f);
	smallDescriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	smallDescriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	std::shared_ptr<TextFormat> sectionHeaderTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	sectionHeaderTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	sectionHeaderTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, L"Play Selection");
	m_title->setTranslation(screenSize.x / 2, 200);

	float2 sectionSize(300, 450);
	m_lobbyListCard = std::make_shared<SelectionCard>(L"listIcon.svg", L"Lobby List", L"Join or create matches with custom settings and play around to your heart's content");
	m_lobbyListCard->setSkew(0, 0);
	m_lobbyListCard->setTranslation(0, 0);
	m_quickplayCard = std::make_shared<SelectionCard>(L"Flag.svg", L"Quickplay", L"Join a match quickly and play with the default match settings");
	m_quickplayCard->setSkew(0, -10);
	m_quickplayCard->setTranslation(-sectionSize.x - 40, tan(10.f * (3.1415f / 180.f)) * sectionSize.x / 2);
	m_sandboxCard = std::make_shared<SelectionCard>(L"depositIcon.svg", L"Sandbox", L"Go in alone to the sandbox mode and explore at your own pace");
	m_sandboxCard->setSkew(0, 10);
	m_sandboxCard->setTranslation(sectionSize.x + 40, tan(10.f * (3.1415f / 180.f)) * sectionSize.x / 2);

	m_group = std::make_shared<UIGroup>();
	m_group->setTranslation(screenSize / 2);
	m_group->addChild(m_lobbyListCard);
	m_group->addChild(m_quickplayCard);
	m_group->addChild(m_sandboxCard);

}

void PlayModeUIState::init()
{
}

void PlayModeUIState::update(double dt)
{
	if (!Client::getInstance()->isConnected())
	{
		m_lobbyListCard->setLocked(true);
		m_quickplayCard->setLocked(true);
	}
	else {
		m_lobbyListCard->setLocked(false);
		m_quickplayCard->setLocked(false);
	}

	// Back button
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		Client::getInstance()->resetClientInfo();
		pop_multi<StartUIState>(false);
	}
	// Background
	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	m_background->setAbsolutePosition(0.0f, x, 0.0f, y);

	m_lobbyListCard->updateInteraction(dt);
	if (m_lobbyListCard->checkMouseClick()) {
		StateItem::push<LobbyListUIState>();
	}

	m_quickplayCard->updateInteraction(dt);
	if (m_quickplayCard->checkMouseClick()) {
		StateItem::push<QuickplayUIState>();
	}

	m_sandboxCard->updateInteraction(dt);
	if (m_sandboxCard->checkMouseClick()) {
		Client::getInstance()->resetClientInfo(); // disconnect client when launching sandbox mode. Will reconnect when returning to menu.
		StartGameEvent event;
		event.dispatch();
	}
}

void PlayModeUIState::draw()
{
}

void PlayModeUIState::drawUI()
{
	Graphics2D::BeginDraw();

	m_background->render();
	m_title->render();
	m_backButton->render();

	m_group->render();

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
		m_mouse.render();

	Graphics2D::EndDraw();
}

void PlayModeUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, 0.f, (float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");

	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
}

void PlayModeUIState::pause()
{
	m_background.reset();
}

void PlayModeUIState::restart()
{
}

