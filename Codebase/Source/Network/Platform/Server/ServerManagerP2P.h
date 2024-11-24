#pragma once
#include "I_Connection.h"

#include "steam_gameserver.h"
#include "isteamnetworking.h"
#include "isteamnetworkingsockets.h"
#include "isteamnetworkingutils.h"

class ServerManagerP2P
{
private:
	bool m_isInitialized = false;
	CSteamID m_steamId = k_steamIDNil;

	HSteamListenSocket m_hListener = k_HSteamListenSocket_Invalid;

	std::vector<std::shared_ptr<I_Connection>> m_clients;

private:
	virtual void onConnect(std::shared_ptr<I_Connection> client) = 0;
	virtual void onDisconnect(std::shared_ptr<I_Connection> client) = 0;
	virtual void onMessage(const std::shared_ptr<I_Connection>& client, int id, DataStream packet) = 0;

	bool findClient(CSteamID clientId, std::shared_ptr<I_Connection>& client) const;
	bool findClient(HSteamNetConnection hConnHandle, std::shared_ptr<I_Connection>& client) const;

	void addClient(std::shared_ptr<I_Connection> client);

	// client connection state
	// All connection changes are handled through this callback
	STEAM_CALLBACK(ServerManagerP2P, onNetConnectionStatusChanged, SteamNetConnectionStatusChangedCallback_t);

public:
	static std::string prettyPrintBytes(float bytes);

	CSteamID getSteamId() const;

	void update(double dt);

	bool initialize();
	void shutdown();

	void disconnectAll();

	void addBot();

	void imguiNetworkStats();

	static DataStream createMessage(int id);
	void broadcast(DataStream& packet, bool reliable = true);
	void broadcast(int id, bool reliable = true);
	template<typename STRUCT>
	void broadcast(int id, const STRUCT& data, bool reliable = true);

	ServerManagerP2P();
	~ServerManagerP2P();
};

template<typename STRUCT>
inline void ServerManagerP2P::broadcast(int id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessage(id);
	packet << data;
	broadcast(packet, reliable);
}
