#pragma once
#include "ClientConnection.h"
#include "NetworkUtility.h"

#include "steam_gameserver.h"
#include "isteamnetworking.h"
#include "isteamnetworkingsockets.h"
#include "isteamnetworkingutils.h"

class ServerManagerP2P
{
private:
	CSteamID m_steamId = k_steamIDNil;

	HSteamListenSocket m_hListener = k_HSteamListenSocket_Invalid;

	std::vector<std::shared_ptr<ClientConnection>> m_clients;

private:
	virtual void onConnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onDisconnect(std::shared_ptr<ClientConnection> client) = 0;
	virtual void onMessage(const std::shared_ptr<ClientConnection>& client, int id, DataStream packet) = 0;

	bool findClient(CSteamID clientId, std::shared_ptr<ClientConnection>& client) const;
	bool findClient(HSteamNetConnection hConnHandle, std::shared_ptr<ClientConnection>& client) const;

	// client connection state
	// All connection changes are handled through this callback
	STEAM_CALLBACK(ServerManagerP2P, onNetConnectionStatusChanged, SteamNetConnectionStatusChangedCallback_t);

public:
	static std::string prettyPrintBytes(float bytes);

	CSteamID getSteamId() const;

	void update(double dt);

	void disconnectAll();

	bool initialize();
	void shutdown();

	void imguiNetworkStats();

	ServerManagerP2P();
	~ServerManagerP2P();
};