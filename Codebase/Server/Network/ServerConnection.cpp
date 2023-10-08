#include "pch.h"
#include "ServerConnection.h"
#include "isteamuser.h"

void ServerConnection::connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout)
{
	if (m_isConnected || m_connectThread.get() != nullptr)
		return; // already connected or trying to connect. Skip call.

	SteamNetworkingIPAddr addr;
	addr.SetIPv4(0x7F000001, 25565);
	m_hServerConnection = SteamNetworkingSockets()->ConnectByIPAddress(addr, 0, nullptr);
}

void ServerConnection::disconnect()
{
	m_isConnected = false;
	onDisconnect();
	m_clientId = 0;
}

void ServerConnection::update(double dt)
{
	if (m_isConnected) {
		SteamNetworkingMessage_t* msg = nullptr;
		int maxMessages = 1;
		if (SteamNetworkingSockets()->ReceiveMessagesOnConnection(m_hServerConnection, &msg, maxMessages) > 0) {
			sf::Packet packet;
			packet.append(msg->GetData(), msg->GetSize());

			int id;
			packet >> id;

			onMessage(id, std::move(packet));

			msg->Release();
		}
	}
}

void ServerConnection::onNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t* pCallback)
{
	/// Connection handle
	HSteamNetConnection hConn = pCallback->m_hConn;

	/// Full connection info
	SteamNetConnectionInfo_t info = pCallback->m_info;

	/// Previous state.  (Current state is in m_info.m_eState)
	ESteamNetworkingConnectionState eOldState = pCallback->m_eOldState;

	ESteamNetworkingConnectionState state = info.m_eState;

	//-----------------------------------------------------------------------------
	// Triggered when a server rejects our connection
	//-----------------------------------------------------------------------------
	if ((eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_Connected) &&
		info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// close the connection with the server
		SteamNetworkingSockets()->CloseConnection(hConn, info.m_eEndReason, nullptr, false);
		std::cout << "Server Connection Closed" << std::endl;
		onConnectAttemptFailure();
		//switch (info.m_eEndReason)
		//{
		//case k_EDRServerReject:
		//	OnReceiveServerAuthenticationResponse(false, 0);
		//	break;
		//case k_EDRServerFull:
		//	OnReceiveServerFullResponse();
		//	break;
		//}
	}
	//-----------------------------------------------------------------------------
	// Triggered if our connection to the server fails
	//-----------------------------------------------------------------------------
	else if ((eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_Connected) &&
		info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
	{
		// failed, error out
		std::cout << "Server Connection Closed. Code: " << info.m_eEndReason << std::endl;
		SteamNetworkingSockets()->CloseConnection(hConn, info.m_eEndReason, nullptr, false);
		onDisconnect();
	}
	//-----------------------------------------------------------------------------
	// Triggered if our connection to the server succeeds
	//-----------------------------------------------------------------------------
	else if (eOldState == k_ESteamNetworkingConnectionState_Connecting &&
		info.m_eState == k_ESteamNetworkingConnectionState_Connected) 
	{
		m_clientId = SteamUser()->GetSteamID().ConvertToUint64();
		m_isConnected = true;
		onConnect();
	}
}

bool ServerConnection::isConnected() const
{
	return m_isConnected;
}

ServerConnection::ServerConnection()
{
	
}

ServerConnection::~ServerConnection()
{

}

ClientId ServerConnection::getClientId() const
{
	return m_clientId;
}

sf::Packet ServerConnection::createMessage(int id)
{
	sf::Packet packet;
	packet << id;
	return packet;
}

void ServerConnection::send(sf::Packet& packet, ProtocolMode mode)
{
	if (m_hServerConnection == k_HSteamNetConnection_Invalid)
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
	EResult res = SteamNetworkingSockets()->SendMessageToConnection(m_hServerConnection, packet.getData(), packet.getDataSize(), flags, nullptr);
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
}

void ServerConnection::send(int id, ProtocolMode mode)
{
	sf::Packet packet = createMessage(id);
	send(packet, mode);
}
