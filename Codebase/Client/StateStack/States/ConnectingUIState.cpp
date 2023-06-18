#include "pch.h"
#include "ConnectingUIState.h"
#include "States.h"
#include "GamePadHandler.h"

ConnectingUIState::ConnectingUIState() : StateItem("ConnectingUIState")
{
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 45.0f);
	generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_cancelButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"Cancel", 10.0f);
	m_connectingText = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y10, 400.0f, 50.0f, GRID_POSITION_TYPE::CENTER), generalTextFormat, L"Connecting . . . ");
}

void ConnectingUIState::init()
{
	m_timer = 0.0;
}

void ConnectingUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);
	m_timer += dt;
	uint8_t lobbyID = Client::getInstance()->m_lobbyId;

	// Go to next menu if timed out. Display a warning message TODO.
	if (m_cancelButton->checkMouseClick() || m_timer > TIMEOUT || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		//pop_one(false);
		push<PlayModeUIState>(); // continue (will stay offline)
	}

	if (Client::getInstance()->m_gameState == ClientGameState::lobbyList)
	{
		pop_one(false);
		//push<LobbyListUIState>();
		push<PlayModeUIState>();
	}

	/*
	switch (Client::getInstance()->m_gameState)
	{
	case ClientGameState::lobbyList:
		pop_one(false);
		push<LobbyListUIState>();
		break;
	case ClientGameState::lobby:
		pop_one(false);
		push<LobbyUIState>();
		break;
	default:
		std::cout << "Connecting to default" << std::endl;
		break;
	}
	*/
	
}

void ConnectingUIState::draw()
{

}

void ConnectingUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();

	m_cancelButton->render();
	m_connectingText->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void ConnectingUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
	m_connectionType = Client::ConnectTo::Nothing;
}

void ConnectingUIState::pause()
{
}

void ConnectingUIState::restart()
{
}
