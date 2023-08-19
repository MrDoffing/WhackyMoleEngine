#pragma once
#include "ClientConnection.h"
#include "TcpConnection.h"
#include "UdpConnection.h"

#include "steam_gameserver.h"
#include "isteamnetworking.h"
#include "isteamnetworkingsockets.h"
#include "isteamnetworkingutils.h"

#define SERVER_VERSION "1.0.0.0"
#define _SERVER_PORT 25565

class Network
{
private:

	HSteamListenSocket m_hListener = k_HSteamListenSocket_Invalid;

	sf::TcpListener m_tcpListener;

	UdpConnection m_udpConnection;

	int m_clientIdentifierCounter = 0;
	std::vector<std::shared_ptr<ClientConnection>> m_clients;

private:
	virtual void onConnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onDisconnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onMessage(const std::shared_ptr<ClientConnection>& client, int id, sf::Packet packet) = 0;

	bool findClient(CSteamID clientId, std::shared_ptr<ClientConnection>& client) const;

	void listenForConnections();

	ClientId genClientId();

	/* Triggered when calling SteamGameServer()->LogOnAnonymous() */
	STEAM_GAMESERVER_CALLBACK(Network, onServerConnected, SteamServersConnected_t);
	STEAM_GAMESERVER_CALLBACK(Network, onServerConnectFailure, SteamServerConnectFailure_t);
	STEAM_GAMESERVER_CALLBACK(Network, onServerDisconnected, SteamServersDisconnected_t);

	// client connection state
	// All connection changes are handled through this callback
	STEAM_GAMESERVER_CALLBACK(Network, onNetConnectionStatusChanged, SteamNetConnectionStatusChangedCallback_t);

public:

	void update(double dt);

	void disconnectAll();

	bool initialize();
	void shutdown();

	Network();
	~Network();
};