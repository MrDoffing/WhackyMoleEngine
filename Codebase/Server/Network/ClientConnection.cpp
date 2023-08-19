#include "pch.h"
#include "ClientConnection.h"

ClientId ClientConnection::getId() const
{
	return m_clientId.ConvertToUint64();
}

bool ClientConnection::isConnected()
{
	return m_connected;
}

sf::Packet ClientConnection::createMessage(int id)
{
	sf::Packet packet;
	packet << id;
	return packet;
}

void ClientConnection::send(int id, ProtocolMode mode)
{
	sf::Packet packet;
	packet << id;
	send(packet, mode);
}

void ClientConnection::send(sf::Packet& packet, ProtocolMode mode)
{
	if (m_hConn == k_HSteamNetConnection_Invalid)
		return;

	int flags = 0;
	switch (mode)
	{
	case ProtocolMode::TCP:
		flags = k_nSteamNetworkingSend_Reliable;
		break;
	case ProtocolMode::UDP:
		flags = k_nSteamNetworkingSend_UnreliableNoDelay;
		break;
	default:
		flags = k_nSteamNetworkingSend_Reliable;
		break;
	}
	EResult res = SteamGameServerNetworkingSockets()->SendMessageToConnection(m_hConn, packet.getData(), packet.getDataSize(), flags, nullptr);
	switch (res)
	{
	case k_EResultOK:
	case k_EResultIgnored:
		break;
	case k_EResultInvalidParam:
		std::cout << ("Failed sending data to server: Invalid connection handle, or the individual message is too big\n");
		break;
	case k_EResultInvalidState:
		std::cout << ("Failed sending data to server: Connection is in an invalid state\n");
		break;
	case k_EResultNoConnection:
		std::cout << ("Failed sending data to server: Connection has ended\n");
		break;
	case k_EResultLimitExceeded:
		std::cout << ("Failed sending data to server: There was already too much data queued to be sent\n");
		break;
	default:
		std::cout << "SendMessageToConnection returned" << res << std::endl;
		break;
	}

	//if (!m_tcp.isConnected())
	//	return; // not connected to client
	//switch (mode)
	//{
	//case ProtocolMode::TCP:
	//	m_tcp.send(packet);
	//	break;
	//case ProtocolMode::UDP:
	//	//m_udp->send(packet, m_ipAddress, m_udpPort);
	//	m_tcp.send(packet);
	//	break;
	//}
}

bool ClientConnection::receive(int& id, sf::Packet& packet)
{
	if (m_hConn == k_HSteamNetConnection_Invalid)
		return false;

	SteamNetworkingMessage_t* msg = nullptr;
	int maxMessages = 1;
	if (SteamGameServerNetworkingSockets()->ReceiveMessagesOnConnection(m_hConn, &msg, maxMessages) > 0) {
		packet.clear();
		packet.append(msg->GetData(), msg->GetSize());

		packet >> id;

		msg->Release();
		return true;
	}
	return false;

	//if (m_tcp.receive(packet) || m_udp->receive(packet, m_ipAddress, m_udpPort)) {
	//	packet >> id;
	//	if (id == -2) {
	//		packet >> m_udpPort; // which udp port is the client listening on.
	//		std::cout << "Client " << m_id << " received udp listening port: " << m_udpPort << std::endl;
	//		return false; // take received packet
	//	}
	//	return true;
	//}
	//return false;
}

void ClientConnection::disconnect()
{
	if (m_connected) {
		m_connected = false;
		if (m_hConn != k_HSteamNetConnection_Invalid) {
			SteamGameServerNetworkingSockets()->CloseConnection(m_hConn, k_ESteamNetConnectionEnd_AppException_Generic, "Lost Connection", false);
			m_hConn = k_HSteamNetConnection_Invalid;
		}
		//m_clientId.Clear(); // should clear it but might cause problem if code reads id before onDisconnect message is thrown.
	}
}

ClientConnection::ClientConnection(CSteamID id, HSteamNetConnection hConn) :
	m_clientId(id),
	m_hConn(hConn),
	m_connected(true)
{

}
