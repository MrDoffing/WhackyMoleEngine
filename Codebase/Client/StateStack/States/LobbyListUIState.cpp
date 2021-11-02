#include "pch.h"
#include "LobbyListUIState.h"
#include "Client.h"
#include "States.h"

LobbyListUIState::LobbyListUIState() : StateItem("LobbyListUIState")
{
	// Create the most common formats we will use
	m_buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	//Create drawables
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), m_buttonTextFormat, L"BACK", 10.0f);
}

void LobbyListUIState::init()
{

}

void LobbyListUIState::update(double dt)
{
	m_background->setPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);
	std::vector<Client::LobbyInfo>* lobbyInfo = Client::getInstance()->getLobbies();

	for (size_t i = 0; i < lobbyInfo->size(); i++)
	{
		//Do we have this lobby?
		bool found = false;
		for (size_t iUi = 0; iUi < m_lobbies.size(); iUi++)
		{
			if (std::to_wstring(lobbyInfo->at(i).lobbyID) == m_lobbies.at(iUi)->m_lobbyName.getText())
			{
				//Update its contents
				found = true;
				m_lobbies.at(iUi)->m_lobbyName.changeText(std::to_wstring(lobbyInfo->at(i).lobbyID));
				m_lobbies.at(iUi)->m_lobbyName.changePosition(1280.f / 10.f, 150.0f, 50.0f + (i * 50.f), 200.f);
				m_lobbies.at(iUi)->m_nrOfPlayers.changeText(std::to_wstring(lobbyInfo->at(i).nrOfPlayers) + L" / 8");
				m_lobbies.at(iUi)->m_nrOfPlayers.changePosition((1280.f / 10.f) + 150.f, 150.0f, 50.0f + (i * 50.f), 200.f);
				break;
			}
		}

		if (!found) //No
		{
			//Then add it!
			std::shared_ptr<LobbyInfo> newLobby = std::make_shared<LobbyInfo>();
			newLobby->m_lobbyID = lobbyInfo->at(i).lobbyID;

			//newLobby.m_joinButton.changeTextPosition((1280.f / 10.f) + 300.f, 150.0f, 50.0f + (i * 50.f), 200.f);
			newLobby->m_joinButton.changeButtonPosition((1280.f / 10.f) + 300.f, (1280.f / 10.f) + 450.f, 50.0f + (i * 50.f), 100.f + (i * 50.f), 1.0f);
			newLobby->m_joinButton.changeTextFormat(m_buttonTextFormat);
			newLobby->m_joinButton.changeText(L"JOIN");
			//newLobby.m_joinButton.changeButtonColor(Color(0xFF0000, 1.0f), Color(0x00FF00, 1.0f), Color(0x0000FF, 1.0f));

			newLobby->m_nrOfPlayers.changePosition((1280.f / 10.f) + 300.f, 150.0f, 50.0f + (i * 50.f), 200.f);
			newLobby->m_nrOfPlayers.changeFormat(m_buttonTextFormat);
			newLobby->m_nrOfPlayers.changeText(std::to_wstring(lobbyInfo->at(i).nrOfPlayers) + L" / 8");

			newLobby->m_lobbyName.changePosition((1280.f / 10.f) + 300.f, 150.0f, 50.0f + (i * 50.f), 200.f);
			newLobby->m_lobbyName.changeFormat(m_buttonTextFormat);
			newLobby->m_lobbyName.changeText(std::to_wstring(lobbyInfo->at(i).lobbyID));

			m_lobbies.push_back(newLobby);
		}
	}

	if (m_backButton->checkMouseClick())
	{
		// Button was clicked!
		// Do an event here (in this case pop)
		Client::getInstance()->resetClientInfo();
		pop_one(false);
	}
	for (size_t i = 0; i < m_lobbies.size(); i++)
	{
		if (m_lobbies.at(i)->m_joinButton.checkMouseClick())
		{
			//Join this lobby
			Client::getInstance()->setConnectTo(Client::ConnectTo::Lobby);
			Client::getInstance()->sendCommand("/join " + std::to_string(m_lobbies.at(i)->m_lobbyID));

			//When we know that we have changed to this lobby we should push to the stack, So this is currently incorrect! TODO
			push<ConnectingUIState>();
		}
	}
}

void LobbyListUIState::draw()
{
}

void LobbyListUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_background->render();
	m_backButton->render();

	for (size_t i = 0; i < m_lobbies.size(); i++)
	{
		m_lobbies.at(i)->m_lobbyName.render();
		m_lobbies.at(i)->m_nrOfPlayers.render();
		m_lobbies.at(i)->m_joinButton.render();
	}

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void LobbyListUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->setNetworkActive(true);
}

void LobbyListUIState::pause()
{
	m_background.reset();
}

void LobbyListUIState::restart()
{
}
