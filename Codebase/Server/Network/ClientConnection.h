#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"

class ClientConnection
{
private:
	static uint64 m_clientIdCounter;
	ClientId m_clientId;
	CSteamID m_steamId;
	HSteamNetConnection m_hConn;
	bool m_connected = false;

public:

public:
	ClientId getId() const;
	CSteamID getSteamId() const;
	HSteamNetConnection getConnectionHandle() const;

	bool isConnected();

	static DataStream createMessage(int id);
	void send(int id, bool reliable = true);
	void send(DataStream& packet, bool reliable = true);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, bool reliable = true);
	bool receive(int& id, DataStream& packet);

	void disconnect();

	ClientConnection(CSteamID id, HSteamNetConnection hConn);
};

template<typename STRUCT>
inline void ClientConnection::send(int id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, reliable);
}
