#include "pch.h"
#include "GameClientConnection.h"

std::shared_ptr<ClientConnection>& GameClientConnection::getConnection()
{
	return m_connection;
}

ClientId GameClientConnection::getId() const
{
	return m_connection->getId();
}

void GameClientConnection::setName(std::string name)
{
	m_name = name;
}

void GameClientConnection::setConnectedGroupId(GroupId gid)
{
	m_connectedGroupId = gid;
}

GroupId GameClientConnection::getConnectedGroupId() const
{
	return m_connectedGroupId;
}

void GameClientConnection::setConnectedLobbyId(int lobbyId)
{
	m_connectedLobbyId = lobbyId;
}

int GameClientConnection::getConnectedLobbyId() const
{
	return m_connectedLobbyId;
}

void GameClientConnection::setNetworkRangeId(UINT64 networkRangeId)
{
	m_networkRangeId = networkRangeId;
}

UINT64 GameClientConnection::getNetworkRangeId() const
{
	return m_networkRangeId;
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
