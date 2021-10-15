#include "pch.h"
#include "ConnectingUIState.h"
#include "Client.h"
#include "States.h"

void ConnectingUIState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (ConnectToServerOrLobby::getEventID() == id)
	{
		const ConnectToServerOrLobby* v = static_cast<const ConnectToServerOrLobby*>(e);
		m_connectionType = v->connectionType;
	}
}

ConnectingUIState::ConnectingUIState() : StateItem("ConnectingUIState")
{
	EventListener::attach<ConnectToServerOrLobby>();
}

void ConnectingUIState::init()
{

	m_timer = 0.0;

	m_buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	m_cancelButton = std::make_shared<Button>(GridPosition(GRID_X::X1, 150.0f, 50.0f, GRID_Y::Y20), m_buttonTextFormat, L"Cancel", 10.0f);

	m_connectingText = std::make_shared<Text>(GridPosition(GRID_X::X10, 150.0f, 50.0f, GRID_Y::Y10), m_buttonTextFormat, L"Connecting . . . ");
}

void ConnectingUIState::update(double dt)
{
	m_timer += dt;
	uint8_t lobbyID = Client::getInstance()->getLobbyId();

	if (m_cancelButton->checkMouseClick() || m_timer > TIMEOUT) //Return if timed out, display an error message TODO
	{
		pop_one(false);
	}

	switch (m_connectionType)
	{
	case ConnectToServerOrLobby::Nothing:
		break;
	case ConnectToServerOrLobby::Server:
		if (Client::getInstance()->isConnected())
		{
			pop_one(false);
			push<LobbyListUIState>();
		}
		break;
	case ConnectToServerOrLobby::Lobby:
		if (Client::getInstance()->getLobbyId() != UINT8_MAX)
		{
			pop_one(false);
			push<LobbyUIState>();
		}
		break;
	default:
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
	m_connectionType = ConnectToServerOrLobby::ConnectTo::Nothing;
}

void ConnectingUIState::pause()
{
}

void ConnectingUIState::restart()
{
}
