#include "pch.h"
#include "ClientConnection.h"

uint64 ClientConnection::m_clientIdCounter = 2; // 1 is reserved for host

HSteamNetConnection ClientConnection::getConnectionHandle() const
{
	return m_hConn;
}

ClientID ClientConnection::getClientId() const
{
	return m_clientId;
}

CSteamID ClientConnection::getSteamId() const
{
	return m_steamId;
}

bool ClientConnection::isConnected()
{
	return m_connected;
}

DataStream ClientConnection::createMessage(int id)
{
	DataStream packet;
	packet << id;
	return packet;
}

void ClientConnection::send(int id, bool reliable)
{
	DataStream packet;
	packet << id;
	send(packet, reliable);
}

void ClientConnection::send(DataStream& packet, bool reliable)
{
	if (m_hConn == k_HSteamNetConnection_Invalid)
		return;

	int flags = (reliable ? k_nSteamNetworkingSend_Reliable : k_nSteamNetworkingSend_UnreliableNoDelay);
	EResult res = SteamNetworkingSockets()->SendMessageToConnection(m_hConn, packet.getDataPtr(), (uint32)packet.getDataSize(), flags, nullptr);
	switch (res)
	{
	case k_EResultOK:
		//std::cout << "Sent Packet, size: " << packet.getDataSize() << " | reliable: " << reliable << std::endl; // DEBUG
	case k_EResultIgnored:
		break;
	case k_EResultInvalidParam:
		std::cout << ("Failed sending data to client: Invalid connection handle, or the individual message is too big\n");
		break;
	case k_EResultInvalidState:
		std::cout << ("Failed sending data to client: Connection is in an invalid state\n");
		break;
	case k_EResultNoConnection:
		std::cout << ("Failed sending data to client: Connection has ended\n");
		break;
	case k_EResultLimitExceeded:
		std::cout << ("Failed sending data to client: There was already too much data queued to be sent\n");
		break;
	default:
		std::cout << "SendMessageToConnection returned" << res << std::endl;
		break;
	}
}

bool ClientConnection::receive(int& id, DataStream& packet)
{
	if (m_hConn == k_HSteamNetConnection_Invalid)
		return false;

	SteamNetworkingMessage_t* msg = nullptr;
	int maxMessages = 1;
	if (SteamNetworkingSockets()->ReceiveMessagesOnConnection(m_hConn, &msg, maxMessages) > 0) {
		packet.clear();
		packet.append(msg->GetData(), msg->GetSize());

		packet >> id;

		msg->Release();
		return true;
	}
	return false;
}

void ClientConnection::disconnect()
{
	if (m_connected) {
		m_connected = false;
		if (m_hConn != k_HSteamNetConnection_Invalid) {
			SteamNetworkingSockets()->CloseConnection(m_hConn, k_ESteamNetConnectionEnd_AppException_Generic, "Lost Connection", false);
			m_hConn = k_HSteamNetConnection_Invalid;
		}
		//m_clientId.Clear(); // should clear it but might cause problem if code reads id before onDisconnect message is thrown.
	}
}

ClientConnection::ClientConnection(CSteamID id, HSteamNetConnection hConn) :
	m_clientId(m_clientIdCounter++),
	m_steamId(id),
	m_hConn(hConn),
	m_connected(true)
{

}
