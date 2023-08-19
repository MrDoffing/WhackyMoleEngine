#pragma once
#include "NetworkUtil.h"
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

	static sf::Packet createMessage(int id);
	void send(int id, ProtocolMode mode = ProtocolMode::TCP);
	void send(sf::Packet& packet, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);
	bool receive(int& id, sf::Packet& packet);

	void disconnect();

	ClientConnection(CSteamID id, HSteamNetConnection hConn);
};

template<typename STRUCT>
inline void ClientConnection::send(int id, const STRUCT& data, ProtocolMode mode)
{
	sf::Packet packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, mode);
}
