#include "pch.h"
#include "ConnectingUIState.h"
#include "States.h"

ConnectingUIState::ConnectingUIState() : StateItem("ConnectingUIState")
{
}

void ConnectingUIState::init()
{

	m_timer = 0.0;

	m_buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	m_cancelButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 100.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), m_buttonTextFormat, L"Cancel", 10.0f);

	m_connectingText = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y10, 100.0f, 50.0f, GRID_POSITION_TYPE::CENTER), m_buttonTextFormat, L"Connecting . . . ");
}

void ConnectingUIState::update(double dt)
{
	m_timer += dt;
	uint8_t lobbyID = Client::getInstance()->getLobbyId();
	m_connectionType = Client::getInstance()->getConnectTo();

	if (m_cancelButton->checkMouseClick() || m_timer > TIMEOUT) //Return if timed out, display an error message TODO
	{
		pop_one(false);
	}

	switch (m_connectionType)
	{
	case Client::ConnectTo::Nothing:
		std::cout << "Connecting to nothing" << std::endl;
		break;
	case Client::ConnectTo::Server:
		if (Client::getInstance()->isConnected())
		{
			pop_one(false);
			push<LobbyListUIState>();
			Client::getInstance()->setConnectTo(Client::ConnectTo::Nothing);
		}
		break;
	case Client::ConnectTo::Lobby:
		if (lobbyID != UINT8_MAX)
		{
			pop_one(false);
			push<LobbyUIState>();
			Client::getInstance()->setConnectTo(Client::ConnectTo::Nothing);
		}
		break;
	default:
		std::cout << "Connecting to default" << std::endl;
		break;
	}
}

void ConnectingUIState::draw()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_cancelButton->render();

	m_connectingText->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void ConnectingUIState::drawUI()
{
}

void ConnectingUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->setNetworkActive(true);
	m_connectionType = Client::ConnectTo::Nothing;
}

void ConnectingUIState::pause()
{
}

void ConnectingUIState::restart()
{
}
