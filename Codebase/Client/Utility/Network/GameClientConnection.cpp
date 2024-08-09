#include "pch.h"
#include "GameClientConnection.h"

std::shared_ptr<ClientConnection>& GameClientConnection::getConnection()
{
	return m_connection;
}

ClientID GameClientConnection::getClientId() const
{
	return m_connection->getClientId();
}

void GameClientConnection::setName(std::string name)
{
	m_name = name;
}

void GameClientConnection::setConnectedGroupId(GroupID gid)
{
	m_connectedGroupId = gid;
}

GroupID GameClientConnection::getConnectedGroupId() const
{
	return m_connectedGroupId;
}

void GameClientConnection::setConnectedLobbyId(LobbyID lobbyId)
{
	m_connectedLobbyId = lobbyId;
}

LobbyID GameClientConnection::getConnectedLobbyId() const
{
	return m_connectedLobbyId;
}

void GameClientConnection::setNetworkRangeId(NetworkRangeID networkRangeId)
{
	m_networkRangeId = networkRangeId;
}

NetworkRangeID GameClientConnection::getNetworkRangeId() const
{
	return m_networkRangeId;
}

void GameClientConnection::setLoadedGame(bool state)
{
	m_loadedGame = state;
}

bool GameClientConnection::hasLoadedGame() const
{
	return m_loadedGame;
}

std::string GameClientConnection::getName() const
{
	return m_name;
}

std::wstring GameClientConnection::getWideName() const
{
	std::wstring name(m_name.begin(), m_name.end());
	return name;
}

GameClientConnection::GameClientConnection(std::shared_ptr<ClientConnection> connection) : m_connection(connection)
{

}

GameClientConnection::~GameClientConnection()
{
}
