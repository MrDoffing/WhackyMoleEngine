#include "pch.h"
#include "Network.h"

void Network::listenForConnections()
{
	std::unique_ptr<sf::TcpSocket> tcpSocket = std::make_unique<sf::TcpSocket>();
	sf::Socket::Status tcpStatus = m_tcpListener.accept(*tcpSocket);
	switch (tcpStatus)
	{
	case sf::Socket::Done: {
		sf::IpAddress ipAddress = tcpSocket->getRemoteAddress();
		unsigned short port = tcpSocket->getRemotePort();
		printf("Client connected to server. IpAddress: %s Port: %i\n", ipAddress.toString().c_str(), port);
		std::shared_ptr<ClientConnection> client = std::make_shared<ClientConnection>(genClientId(), std::move(tcpSocket), &m_udpConnection);
		m_clients.push_back(client);
		{ // send id to connected player
			int predefinedId_setClientId = -1; // -1 is reserved for client id
			client->send(predefinedId_setClientId, client->getId());
		}
		onConnect(client);
		break;
	}
	case sf::Socket::NotReady:
		break;
	case sf::Socket::Partial:
		break;
	case sf::Socket::Disconnected:
		break;
	case sf::Socket::Error:
		break;
	default:
		break;
	}
}

ClientId Network::genClientId()
{
	return m_clientIdentifierCounter++;
}

void Network::onServerConnected(SteamServersConnected_t* pCallback)
{

}

void Network::onServerConnectFailure(SteamServerConnectFailure_t* pCallback)
{

}

void Network::onServerDisconnected(SteamServersDisconnected_t* pCallback)
{

}

void Network::update(double dt)
{
	// check for connection
	listenForConnections();

	// remove disconnected clients
	for (int i = m_clients.size() - 1; i >= 0; i--) // backwards loop
	{
		if (!m_clients[i]->isConnected()) {
			onDisconnect(m_clients[i]);
			m_clients[i]->disconnect();
			std::cout << "Client " << m_clients[i]->getId() << " disconnected! IpAddress: " << m_clients[i]->getIpAddress().toString() << std::endl;
			m_clients.erase(m_clients.begin() + i);
		}
	}
	if (!m_udpConnection.isConnected()) {
		m_udpConnection.disconnect();
		std::cout << "UDP Socket disconnected!" << std::endl;
	}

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
	{
		onDisconnect(m_clients[i]);
		m_clients[i]->disconnect();
		m_clients.erase(m_clients.begin() + i);
	}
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
		//SteamGameServer()->SetModDir("MineralMadness");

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
	addr.SetIPv4(0x7f000001, _SERVER_PORT); // local host
	m_hListener = SteamGameServerNetworkingSockets()->CreateListenSocketIP(addr, 0, nullptr);

	return true;
}

void Network::shutdown()
{
	// Shutdown the SteamAPI
	SteamGameServer_Shutdown();
}

Network::Network()
{
	m_tcpListener.setBlocking(false);
	sf::Socket::Status status = m_tcpListener.listen(NETWORK_PORT);
	if (status != sf::Socket::Done) {
		LOG_WARNING_CODE("Failed listening on port " + std::to_string(NETWORK_PORT), status);
	}
	m_udpConnection.connect(NETWORK_PORT);
}

Network::~Network()
{
	m_udpConnection.disconnect();
}
