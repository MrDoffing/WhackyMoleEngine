#include "pch.h"
#include "Network.h"

bool Network::findClient(CSteamID clientId, std::shared_ptr<ClientConnection>& client) const
{
	uint64_t targetClientId = clientId.ConvertToUint64();
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients[i]->getId() == targetClientId) {
			client = m_clients[i];
			return true;
		}
	}
	return false;
}

void Network::listenForConnections()
{
	//std::unique_ptr<sf::TcpSocket> tcpSocket = std::make_unique<sf::TcpSocket>();
	//sf::Socket::Status tcpStatus = m_tcpListener.accept(*tcpSocket);
	//switch (tcpStatus)
	//{
	//case sf::Socket::Done: {
	//	sf::IpAddress ipAddress = tcpSocket->getRemoteAddress();
	//	unsigned short port = tcpSocket->getRemotePort();
	//	printf("Client connected to server. IpAddress: %s Port: %i\n", ipAddress.toString().c_str(), port);
	//	std::shared_ptr<ClientConnection> client = std::make_shared<ClientConnection>(genClientId(), std::move(tcpSocket), &m_udpConnection);
	//	m_clients.push_back(client);
	//	{ // send id to connected player
	//		int predefinedId_setClientId = -1; // -1 is reserved for client id
	//		client->send(predefinedId_setClientId, client->getId());
	//	}
	//	onConnect(client);
	//	break;
	//}
	//case sf::Socket::NotReady:
	//	break;
	//case sf::Socket::Partial:
	//	break;
	//case sf::Socket::Disconnected:
	//	break;
	//case sf::Socket::Error:
	//	break;
	//default:
	//	break;
	//}
}

ClientId Network::genClientId()
{
	return m_clientIdentifierCounter++;
}

void Network::onServerConnected(SteamServersConnected_t* pCallback)
{
	std::cout << "Server connected to steam server" << std::endl;
}

void Network::onServerConnectFailure(SteamServerConnectFailure_t* pCallback)
{
	std::cout << "Server failed to connect to steam server" << std::endl;
}

void Network::onServerDisconnected(SteamServersDisconnected_t* pCallback)
{
	std::cout << "Server disconnected from steam server" << std::endl;
}

void Network::onNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t* pCallback)
{
	/// Connection handle
	HSteamNetConnection hConn = pCallback->m_hConn;

	/// Full connection info
	SteamNetConnectionInfo_t info = pCallback->m_info;

	/// Previous state.  (Current state is in m_info.m_eState)
	ESteamNetworkingConnectionState eOldState = pCallback->m_eOldState;

	ESteamNetworkingConnectionState state = info.m_eState;

	// Check if a client has connected
	if (info.m_hListenSocket &&
		eOldState == k_ESteamNetworkingConnectionState_None &&
		info.m_eState == k_ESteamNetworkingConnectionState_Connecting) {

		// Found one.  "Accept" the connection.
		EResult res = SteamGameServerNetworkingSockets()->AcceptConnection(hConn);
		if (res != k_EResultOK)
		{
			SteamGameServerNetworkingSockets()->CloseConnection(hConn, k_ESteamNetConnectionEnd_AppException_Generic, "Failed to accept connection", false);
		}
	}
	// Check if a client has disconnected
	else if ((eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_Connected) &&
		info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// Handle disconnect
		std::shared_ptr<ClientConnection> client;
		if (findClient(info.m_identityRemote.GetSteamID(), client)) {
			client->disconnect();
		}
	}
	// Check if client has connected successfully
	else if (eOldState == k_ESteamNetworkingConnectionState_Connecting && 
		info.m_eState == k_ESteamNetworkingConnectionState_Connected)
	{
		CSteamID id = info.m_identityRemote.GetSteamID();
		std::shared_ptr<ClientConnection> client = std::make_shared<ClientConnection>(id, hConn);
		m_clients.push_back(client);
		onConnect(client);
	}
}

void Network::update(double dt)
{
	//// check for connection
	//listenForConnections();

	// remove disconnected clients
	for (int i = m_clients.size() - 1; i >= 0; i--) // backwards loop
	{
		if (!m_clients[i]->isConnected()) {
			onDisconnect(m_clients[i]);
			std::cout << "Client " << m_clients[i]->getId() << " disconnected!" << std::endl;
			m_clients.erase(m_clients.begin() + i);
		}
	}
	//if (!m_udpConnection.isConnected()) {
	//	m_udpConnection.disconnect();
	//	std::cout << "UDP Socket disconnected!" << std::endl;
	//}

	// distribute messages
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		int id;
		sf::Packet packet;
		while (m_clients[i]->receive(id, packet)) {
			onMessage(m_clients[i], id, std::move(packet));
		}
	}
}

void Network::disconnectAll()
{
	for (int i = m_clients.size() - 1; i >= 0; i--) // backwards loop
		m_clients[i]->disconnect();
}

bool Network::initialize()
{
	// SteamAPI setup
	if (!SteamGameServer_Init(INADDR_ANY, _SERVER_PORT, _SERVER_PORT + 1, EServerMode::eServerModeAuthenticationAndSecure, SERVER_VERSION))
	{
		std::cout << "Fatal Error: Failed to initialize steam game server (SteamGameServer_Init() failed)." << std::endl;
		return false;
	}

	if (SteamGameServer())
	{
		//// Set the "game dir".
		//// This is currently required for all games.  However, soon we will be
		//// using the AppID for most purposes, and this string will only be needed
		//// for mods.  it may not be changed after the server has logged on
		SteamGameServer()->SetModDir("MineralMadness");

		// These fields are currently required, but will go away soon.
		// See their documentation for more info
		SteamGameServer()->SetProduct("MineralMadnessServer");
		SteamGameServer()->SetGameDescription("Mineral Madness Server");

		//SteamGameServer()->SetSpectatorPort( ... );
		//SteamGameServer()->SetSpectatorServerName( ... );

		// Initiate Anonymous logon.
		// Coming soon: Logging into authenticated, persistent game server account
		SteamGameServer()->LogOnAnonymous();

		// Initialize the peer to peer connection process.  This is not required, but we do it
		// because we cannot accept connections until this initialization completes, and so we
		// want to start it as soon as possible.
		SteamNetworkingUtils()->InitRelayNetworkAccess();

		//// We want to actively update the master server with our presence so players can
		//// find us via the steam matchmaking/server browser interfaces
		//SteamGameServer()->SetAdvertiseServerActive(true);
	}
	else
	{
		std::cout << "SteamGameServer() interface is invalid" << std::endl;
	}

	SteamNetworkingIPAddr addr;
	addr.SetIPv4(0x7f000001, _SERVER_PORT);
	m_hListener = SteamGameServerNetworkingSockets()->CreateListenSocketIP(addr, 0, nullptr);

	return true;
}

void Network::shutdown()
{
	SteamGameServerNetworkingSockets()->CloseListenSocket(m_hListener);
	m_hListener = k_HSteamListenSocket_Invalid;

	SteamGameServer()->LogOff();

	// Shutdown the SteamAPI
	SteamGameServer_Shutdown();
}

Network::Network()
{
	//m_tcpListener.setBlocking(false);
	//sf::Socket::Status status = m_tcpListener.listen(NETWORK_PORT);
	//if (status != sf::Socket::Done) {
	//	LOG_WARNING_CODE("Failed listening on port " + std::to_string(NETWORK_PORT), status);
	//}
	//m_udpConnection.connect(NETWORK_PORT);
}

Network::~Network()
{
	//m_udpConnection.disconnect();
}
