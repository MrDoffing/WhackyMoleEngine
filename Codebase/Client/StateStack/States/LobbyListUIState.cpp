#include "pch.h"
#include "LobbyListUIState.h"
#include "Client.h"

LobbyListUIState::LobbyListUIState() : StateItem("LobbyListUIState")
{
}

void LobbyListUIState::init()
{
	// Create the most common formats we will use
	m_buttonTextFormat = std::unique_ptr<TextFormat>(new TextFormat(L"Gogono Cocoa Mochi", 30.0f));

	//Create drawables
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X1, 150.0f, 50.0f, GRID_Y::Y20), m_buttonTextFormat->GetFormat(), L"BACK", 10.0f);
}

void LobbyListUIState::update(double dt)
{
	std::vector<Client::LobbyInfo>* lobbyInfo = Client::getInstance()->getLobbies();

	for (size_t i = 0; i < lobbyInfo->size(); i++)
	{
		//You were here!
	}

	if (m_backButton->checkMouseClick())
	{
		// Button was clicked!
		// Do an event here (in this case pop)
		pop_one(false);
	}
}

void LobbyListUIState::draw()
{
}

void LobbyListUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_backButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void LobbyListUIState::play()
{
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->setNetworkActive(true);
}

void LobbyListUIState::pause()
{
}

void LobbyListUIState::restart()
{
}
