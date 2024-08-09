#pragma once
#include "ServerManagerP2P.h"
#include "GameClientConnection.h"
#include "NetworkIdSystem.h"

#define SERVER_TICK_RATE 30.0

class GameServer : public ServerManagerP2P
{
private:
	ClientID m_clientId = 1; // host is always 1

	/* Clients */
	std::vector<std::shared_ptr<GameClientConnection>> m_clients;

	// game loading
	bool m_matchStarted = false;
	bool m_hostLoadedGame = false;

	/* Network Id Generator System */
	NetworkIdSystem m_netIdSys;
	NetworkIdGenerator m_netIdGen;

	void onConnect(std::shared_ptr<ClientConnection> client) override;
	void onDisconnect(std::shared_ptr<ClientConnection> client) override;
	void onMessage(const std::shared_ptr<ClientConnection>& clientConnection, int id, DataStream receivedPacket) override;

public:
	const std::vector<std::shared_ptr<GameClientConnection>>& getClients() const;
	std::shared_ptr<GameClientConnection> getClient(ClientID clientId);
	std::shared_ptr<GameClientConnection> getClient(CSteamID steamId);

	ClientID getClientId() const;

	NetworkIdGenerator& getNetworkIdGenerator();

	void loadedGame();

	//Update
	void update(double dt);

	//Imgui
	void imguiProperties();

	//Constructor
	GameServer();

	//Destructor
	~GameServer();
};