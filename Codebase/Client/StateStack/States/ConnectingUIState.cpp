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
	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	m_background->setAbsolutePosition(0.0f, x, 0.0f, y);

	m_timer += dt;
	uint8_t lobbyID = Client::getInstance()->m_lobbyId;
	m_connectionType = Client::getInstance()->m_connectingTo;

	if (m_cancelButton->checkMouseClick() || m_timer > TIMEOUT || GP::getInstance()->gamePadPressed(GamePadButton::B)) //Return if timed out, display an error message TODO
	{
		pop_one(false);
	}

	switch (m_connectionType)
	{
	case Client::ConnectTo::Nothing:
		std::cout << "Connecting to nothing" << std::endl;
		break;
	case Client::ConnectTo::Server:
		if (Client::getInstance()->m_connected)
		{
			pop_one(false);
			push<LobbyListUIState>();
			Client::getInstance()->m_connectingTo = Client::ConnectTo::Nothing;
		}
		break;
	case Client::ConnectTo::Lobby:
		if (lobbyID != UINT8_MAX)
		{
			pop_one(false);
			push<LobbyUIState>();
			Client::getInstance()->m_connectingTo = Client::ConnectTo::Nothing;
		}
		break;
	default:
		std::cout << "Connecting to default" << std::endl;
		break;
	}
}

void ConnectingUIState::draw()
{

}

void ConnectingUIState::drawUI()
{
	Graphics2D::BeginDraw();

	m_background->render();

	m_cancelButton->render();
	m_connectingText->render();

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	Graphics2D::EndDraw();
}

void ConnectingUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
	m_connectionType = Client::ConnectTo::Nothing;
}

void ConnectingUIState::pause()
{
	m_background.reset();
}

void ConnectingUIState::restart()
{
}
