#pragma once
#include "NetworkUtility.h"
#include "ClientConnection.h"

class GameClientConnection
{
private:
	std::shared_ptr<ClientConnection> m_connection;

	std::string m_name;

	int m_connectedLobbyId = -1; // lobby reference (can only be in one lobby at the time)
	GroupId m_connectedGroupId = -1; // group reference (can only be in one group at the time)
	UINT64 m_networkRangeId = 0;

private:

public:
	std::shared_ptr<ClientConnection>& getConnection();
	ClientId getId() const;
	void setName(std::string name);
	std::string getName() const;
	std::wstring getWideName() const;

	void setConnectedGroupId(GroupId gid);
	GroupId getConnectedGroupId() const;

	void setConnectedLobbyId(int lobbyId);
	int getConnectedLobbyId() const;

	void setNetworkRangeId(UINT64 networkRangeId);
	UINT64 getNetworkRangeId() const;

	GameClientConnection(std::shared_ptr<ClientConnection> connection);
	~GameClientConnection();
};

class Spectator
{
private:
	std::shared_ptr<GameClientConnection> m_client;

public:
	std::shared_ptr<GameClientConnection> getClient() const { return m_client; }

	Spectator(std::shared_ptr<GameClientConnection> client) : m_client(client) {}
};
