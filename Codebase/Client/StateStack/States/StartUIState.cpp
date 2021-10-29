#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"
#include "States.h"
#include "Client.h"

StartUIState::StartUIState() : StateItem("StartUIState")
{
	// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 120.0f);

	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Mineral Madness");

	// Create buttons
	m_playButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"PLAY", 10.0f);
	m_sandboxButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y12, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"SANDBOX", 10.0f);
	m_settingsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y14, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"SETTINGS", 10.0f);
	m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y16, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"CONTROLS", 10.0f);
#if DEV_MODE
	m_testingStateButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y18, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"TESTING STATE", 10.0f);
#endif
	m_exitButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"EXIT", 10.0f);
}

void StartUIState::init()
{
}

void StartUIState::update(double dt)
{
	m_background->changePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);

	if (m_playButton->checkMouseClick())
	{
		// For lobby
		Client::getInstance()->setConnectTo(Client::ConnectTo::Server);
		push<ConnectingUIState>();
	}

	if (m_sandboxButton->checkMouseClick())
	{
		// For single player
		push<PlayState>();
	}

	if (m_settingsButton->checkMouseClick())
	{
		push<SettingsUIState>();
		//pop_one(false);
	}

	if (m_controlsButton->checkMouseClick())
	{
		push<SettingsUIState>();
		//pop_one(false);
	}

#if DEV_MODE
	if (m_testingStateButton->checkMouseClick())
	{
		push<TestingState>();
		//pop_one(false);
	}
#endif

	if (m_exitButton->checkMouseClick())
	{
		pop_one(false);
	}
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	// All UI drawcalls have to happen inbetween BeginDraw() and EndDraw()
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();
	m_background->render();

	m_title->render();
	m_playButton->render();
	m_sandboxButton->render();
	m_settingsButton->render();
	m_controlsButton->render();
#if DEV_MODE
	m_testingStateButton->render();
#endif
	m_exitButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void StartUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
	Client::getInstance()->setNetworkActive(false);
}

void StartUIState::pause()
{
	m_background.reset();
}

void StartUIState::restart()
{
}
