#pragma once
#include "ServerManagerP2P.h"
#include "GameClientConnection.h"
#include "NetworkIdSystem.h"

#define SERVER_TICK_RATE 30.0

class GameServer : public ServerManagerP2P
{
private:
	/* Clients */
	std::vector<std::shared_ptr<GameClientConnection>> m_clients;

	// game loading
	bool m_matchStarted = false;

	/* Network Id Generator System */
	NetworkIdSystem m_netIdSys;

	void onConnect(std::shared_ptr<I_Connection> client) override;
	void onDisconnect(std::shared_ptr<I_Connection> client) override;
	void onMessage(const std::shared_ptr<I_Connection>& clientConnection, int id, DataStream receivedPacket) override;

	void handleStartMatchEvent();

public:
	const std::vector<std::shared_ptr<GameClientConnection>>& getClients() const;
	std::shared_ptr<GameClientConnection> getClient(ClientID clientId) const;
	std::shared_ptr<GameClientConnection> getClient(CSteamID steamId) const;

	//Update
	void update(double dt);

	//Imgui
	void imguiProperties();

	//Constructor
	GameServer();

	//Destructor
	~GameServer();
};