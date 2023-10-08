#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"

class ClientConnection
{
private:
	CSteamID m_clientId;
	HSteamNetConnection m_hConn;
	bool m_connected = false;

public:

public:
	ClientId getId() const;
	HSteamNetConnection getConnectionHandle() const;

	bool isConnected();

	static DataStream createMessage(int id);
	void send(int id, ProtocolMode mode = ProtocolMode::TCP);
	void send(DataStream& packet, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
	bool receive(int& id, DataStream& packet);

	void disconnect();

	ClientConnection(CSteamID id, HSteamNetConnection hConn);
};

template<typename STRUCT>
inline void ClientConnection::send(int id, const STRUCT& data, ProtocolMode mode)
{
	DataStream packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, mode);
}
