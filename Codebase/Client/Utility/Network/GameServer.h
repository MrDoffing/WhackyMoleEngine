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

	/* Network Id Generator System */
	NetworkIdSystem m_netIdSys;

	/* Client Functions */
	std::shared_ptr<GameClientConnection> getClient(ClientID clientId);

	void onConnect(std::shared_ptr<ClientConnection> client) override;
	void onDisconnect(std::shared_ptr<ClientConnection> client) override;
	void onMessage(const std::shared_ptr<ClientConnection>& clientConnection, int id, DataStream receivedPacket) override;

public:
	//Constructor
	GameServer();

	//Destructor
	~GameServer();

	ClientID getClientId() const;

	//Update
	void update(double dt);

	//Imgui
	void imguiProperties();
};