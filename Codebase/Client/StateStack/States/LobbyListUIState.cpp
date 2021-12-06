#include "pch.h"
#include "LobbyListUIState.h"
#include "Client.h"
#include "States.h"
#include "GamePadHandler.h"

LobbyListUIState::LobbyListUIState() : StateItem("LobbyListUIState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	m_buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), mainTitleTextFormat, L"Lobby list");
	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), m_buttonTextFormat, L"BACK", 10.0f);

	m_lobbyNumberDescriptor = std::make_unique<Text>(GridPosition(GRID_X::X5, GRID_Y::Y4, 200.0f, 40.0f, GRID_POSITION_TYPE::CENTER), m_generalTextFormat, L"LOBBY");
	m_lobbyPlayerDescriptor = std::make_unique<Text>(GridPosition(GRID_X::X9, GRID_Y::Y4, 120.0f, 40.0f, GRID_POSITION_TYPE::CENTER), m_generalTextFormat, L"PLAYERS");
	m_lobbyStatusDescriptor = std::make_unique<Text>(GridPosition(GRID_X::X15, GRID_Y::Y4, 150.0f, 40.0f, GRID_POSITION_TYPE::CENTER), m_generalTextFormat, L"STATUS");
}

void LobbyListUIState::init()
{

}

void LobbyListUIState::update(double dt)
{
	if (Client::getInstance()->m_gameState != ClientGameState::lobbyList)
	{
		if (Client::getInstance()->m_gameState == ClientGameState::lobby)
		{
			push<LobbyUIState>();
		}
		else
		{
			Client::getInstance()->resetClientInfo();
			pop_one(false);
		}
	}

	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		Client::getInstance()->resetClientInfo();
		pop_one(false);
	}
		
	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	m_background->setAbsolutePosition(0.0f, x, 0.0f, y);
	std::vector<Client::LobbyInfo>* lobbyInfo = &Client::getInstance()->m_lobbys;

	// For the amount of lobbies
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
				m_lobbies.at(iUi)->m_lobbyName.setText(std::to_wstring(lobbyInfo->at(i).lobbyID));
				m_lobbies.at(iUi)->m_nrOfPlayers.setText(std::to_wstring(lobbyInfo->at(i).nrOfPlayers) + L" / 8");
				if (lobbyInfo->at(i).inLobby)
				{
					if (lobbyInfo->at(i).nrOfPlayers == 8)
						m_lobbies.at(iUi)->m_lobbyStatus.setText(L"FULL");
					else
						m_lobbies.at(iUi)->m_lobbyStatus.setText(L"OPEN");
				}
				else
				{
					m_lobbies.at(iUi)->m_lobbyStatus.setText(L"IN MATCH");
				}
				break;
			}
		}

		if (!found) //No
		{
			//Then add it!
			std::shared_ptr<LobbyInfo> newLobby = std::make_shared<LobbyInfo>();
			newLobby->m_lobbyID = lobbyInfo->at(i).lobbyID;

			float startingRow = 6;
			GRID_Y row = static_cast<GRID_Y>(startingRow + i * 2);
			newLobby->m_lobbyName.setGridPosition(GridPosition(GRID_X::X6, row, 200.0f, 40.0f, GRID_POSITION_TYPE::CENTER));
			newLobby->m_nrOfPlayers.setGridPosition(GridPosition(GRID_X::X10, row, 100.0f, 40.0f, GRID_POSITION_TYPE::CENTER));
			newLobby->m_lobbyStatus.setGridPosition(GridPosition(GRID_X::X15, row, 150.0f, 40.0f, GRID_POSITION_TYPE::CENTER));
			newLobby->m_joinButton.setGridPosition(GridPosition(GRID_X::XMAX, row, 170.0f, 45.0f, GRID_POSITION_TYPE::CENTER));

			newLobby->m_lobbyName.setFormat(m_generalTextFormat);
			newLobby->m_nrOfPlayers.setFormat(m_generalTextFormat);
			newLobby->m_lobbyStatus.setFormat(m_generalTextFormat);
			newLobby->m_joinButton.setTextFormat(m_buttonTextFormat);

			newLobby->m_lobbyName.setText(std::to_wstring(lobbyInfo->at(i).lobbyID));
			newLobby->m_nrOfPlayers.setText(std::to_wstring(lobbyInfo->at(i).nrOfPlayers) + L" / 8");
			if (lobbyInfo->at(i).inLobby)
			{
				if(lobbyInfo->at(i).nrOfPlayers == 8)
					newLobby->m_lobbyStatus.setText(L"OPEN");
				else
					newLobby->m_lobbyStatus.setText(L"FULL");
			}
			else
			{
				newLobby->m_lobbyStatus.setText(L"IN MATCH");
			}
			newLobby->m_joinButton.setText(L"JOIN");

			m_lobbies.push_back(newLobby);
		}
	}

	for (size_t i = 0; i < m_lobbies.size(); i++)
	{
		if (i < lobbyInfo->size())
		{
			if(lobbyInfo->at(i).inLobby)
				m_lobbies.at(i)->m_joinButton.setText(L"JOIN");
			else
				m_lobbies.at(i)->m_joinButton.setText(L"SPECTATE");

			if (m_lobbies.at(i)->m_joinButton.checkMouseClick())
			{
				if (lobbyInfo->at(i).inLobby && lobbyInfo->at(i).nrOfPlayers < 8)
				{
					//Join this lobby
					//Client::getInstance()->m_connectingTo = Client::ConnectTo::Lobby;
					Client::getInstance()->joinLobby(m_lobbies.at(i)->m_lobbyID);
					//Client::getInstance()->m_gameState = ClientGameState::lobby;

					//When we know that we have changed to this lobby we should push to the stack, So this is currently incorrect! TODO
					//push<ConnectingUIState>();
				}
				else if (!lobbyInfo->at(i).inLobby)
				{
					//Client::getInstance()->m_connectingTo = Client::ConnectTo::Lobby;
					Client::getInstance()->spectateLobby(m_lobbies.at(i)->m_lobbyID);
					//push<ConnectingUIState>();
				}
			}
		}
	}
}

void LobbyListUIState::draw()
{
}

void LobbyListUIState::drawUI()
{
	Graphics2D::BeginDraw();

	std::vector<Client::LobbyInfo>* lobbyInfo = &Client::getInstance()->m_lobbys;

	m_background->render();
	m_title->render();
	m_backButton->render();

	m_lobbyNumberDescriptor->render();
	m_lobbyPlayerDescriptor->render();
	m_lobbyStatusDescriptor->render();

	for (size_t i = 0; i < m_lobbies.size(); i++)
	{
		m_lobbies.at(i)->m_lobbyName.render();
		m_lobbies.at(i)->m_nrOfPlayers.render();
		m_lobbies.at(i)->m_lobbyStatus.render();
		if (i < lobbyInfo->size())
		{
			if ( (lobbyInfo->at(i).inLobby && lobbyInfo->at(i).nrOfPlayers < 8) || !lobbyInfo->at(i).inLobby)
			{
				m_lobbies.at(i)->m_joinButton.render();
			}
		}
	}

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	Graphics2D::EndDraw();
}

void LobbyListUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");

	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
}

void LobbyListUIState::pause()
{
	m_background.reset();
}

void LobbyListUIState::restart()
{
}
