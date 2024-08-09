#pragma once
#include "NetworkUtility.h"
#include "ClientConnection.h"

class GameClientConnection
{
private:
	std::shared_ptr<ClientConnection> m_connection;

	std::string m_name;

	LobbyID m_connectedLobbyId = LOBBY_ID_NULL; // lobby reference (can only be in one lobby at the time)
	GroupID m_connectedGroupId = GROUP_ID_NULL; // group reference (can only be in one group at the time)
	NetworkRangeID m_networkRangeId = NETWORK_RANGE_ID_NULL;

	bool m_loadedGame = false;

private:

public:
	std::shared_ptr<ClientConnection>& getConnection();
	ClientID getClientId() const;
	void setName(std::string name);
	std::string getName() const;
	std::wstring getWideName() const;

	void setConnectedGroupId(GroupID gid);
	GroupID getConnectedGroupId() const;

	void setConnectedLobbyId(LobbyID lobbyId);
	LobbyID getConnectedLobbyId() const;

	void setNetworkRangeId(NetworkRangeID networkRangeId);
	NetworkRangeID getNetworkRangeId() const;

	void setLoadedGame(bool state);
	bool hasLoadedGame() const;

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
