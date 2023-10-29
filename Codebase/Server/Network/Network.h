#pragma once
#include "ClientConnection.h"
#include "NetworkUtility.h"

#include "steam_gameserver.h"
#include "isteamnetworking.h"
#include "isteamnetworkingsockets.h"
#include "isteamnetworkingutils.h"

class Network
{
private:
	HSteamListenSocket m_hListener = k_HSteamListenSocket_Invalid;

	std::vector<std::shared_ptr<ClientConnection>> m_clients;

private:
	virtual void onConnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onDisconnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onMessage(const std::shared_ptr<ClientConnection>& client, int id, DataStream packet) = 0;

	bool findClient(CSteamID clientId, std::shared_ptr<ClientConnection>& client) const;
	bool findClient(HSteamNetConnection hConnHandle, std::shared_ptr<ClientConnection>& client) const;


	/* Triggered when calling SteamGameServer()->LogOnAnonymous() */
	STEAM_GAMESERVER_CALLBACK(Network, onServerConnected, SteamServersConnected_t);
	STEAM_GAMESERVER_CALLBACK(Network, onServerConnectFailure, SteamServerConnectFailure_t);
	STEAM_GAMESERVER_CALLBACK(Network, onServerDisconnected, SteamServersDisconnected_t);

	// client connection state
	// All connection changes are handled through this callback
	STEAM_GAMESERVER_CALLBACK(Network, onNetConnectionStatusChanged, SteamNetConnectionStatusChangedCallback_t);

public:
	static std::string prettyPrintBytes(float bytes);

	void update(double dt);

	void disconnectAll();

	bool initialize();
	void shutdown();

	void imguiNetworkStats();

	Network();
	~Network();
};