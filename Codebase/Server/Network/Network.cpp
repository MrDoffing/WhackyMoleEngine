#include "pch.h"
#include "Network.h"
#include "ErrorLogger.h"

bool Network::findClient(CSteamID clientId, std::shared_ptr<ClientConnection>& client) const
{
	uint64_t targetClientId = clientId.ConvertToUint64();
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients[i]->getSteamId() == targetClientId) {
			client = m_clients[i];
			return true;
		}
	}
	return false;
}

bool Network::findClient(HSteamNetConnection hConnHandle, std::shared_ptr<ClientConnection>& client) const
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients[i]->getConnectionHandle() == hConnHandle) {
			client = m_clients[i];
			return true;
		}
	}
	return false;
}

std::string Network::prettyPrintBytes(float bytes)
{
	std::vector<std::string> measurements = {
		"B", "KB", "MB", "GB"
	};
	int maxSteps = (int)measurements.size() - 1;
	int steps = 0;
	while (bytes > 1024 && steps < maxSteps)
	{
		bytes /= 1024;
		steps++;
	}
	char txt[256];
	memset(txt, 0, 256);
	int chCount = sprintf_s(txt, 256, "%.2f %s", bytes, measurements[steps].c_str());
	if (chCount == -1)
		return std::string();
	return std::string(txt, chCount);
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
	ESteamNetworkingConnectionState eNewState = info.m_eState;

	// Check if a client has connected
	if (info.m_hListenSocket &&
		eOldState == k_ESteamNetworkingConnectionState_None &&
		eNewState == k_ESteamNetworkingConnectionState_Connecting) {

		// Found one.  "Accept" the connection.
		EResult res = SteamGameServerNetworkingSockets()->AcceptConnection(hConn);
		if (res != k_EResultOK)
		{
			std::cout << "Accept Connection Failed. Code: " << info.m_eEndReason << std::endl;
			SteamGameServerNetworkingSockets()->CloseConnection(hConn, k_ESteamNetConnectionEnd_AppException_Generic, "Failed to accept connection", false);
		}
	}
	// Check if a client has disconnected
	else if (eOldState == k_ESteamNetworkingConnectionState_Connecting &&
		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// Handle disconnect
		std::shared_ptr<ClientConnection> client;
		if (findClient(hConn, client)) {
			std::cout << "Client Connection Failed. Code: " << info.m_eEndReason << std::endl;
			client->disconnect();
		}
	}
	else if (eOldState == k_ESteamNetworkingConnectionState_Connected &&
		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// Handle disconnect
		std::shared_ptr<ClientConnection> client;
		if (findClient(hConn, client)) {
			std::cout << "Client Connection Closed. Code: " << info.m_eEndReason << std::endl;
			onDisconnect(client);
			client->disconnect();
		}
	}
	// Check if a client has disconnected
	else if (eOldState == k_ESteamNetworkingConnectionState_Connecting &&
		eNewState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
	{
		// Handle disconnect
		std::shared_ptr<ClientConnection> client;
		if (findClient(hConn, client)) {
			std::cout << "Client Connection Failed. Code: " << info.m_eEndReason << std::endl;
			client->disconnect();
		}
	}
	// Check if a client has disconnected
	else if (eOldState == k_ESteamNetworkingConnectionState_Connected &&
		eNewState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
	{
		// Handle disconnect
		std::shared_ptr<ClientConnection> client;
		if (findClient(hConn, client)) {
			std::cout << "Client Connection Closed. Code: " << info.m_eEndReason << std::endl;
			onDisconnect(client);
			client->disconnect();
		}
	}
	// Check if client has connected successfully
	else if (eOldState == k_ESteamNetworkingConnectionState_Connecting &&
		eNewState == k_ESteamNetworkingConnectionState_Connected)
	{
		CSteamID id = info.m_identityRemote.GetSteamID();
		std::shared_ptr<ClientConnection> client = std::make_shared<ClientConnection>(id, hConn);
		m_clients.push_back(client);
		std::cout << "Client Connected. SteamID: " << id.ConvertToUint64() << " ClientID: " << client->getId() << std::endl;

		// send client id to client
		DataStream clientIdMessage;
		clientIdMessage << int(-1) << client->getId(); // -1 is reserved for syncing client id to client
		client->send(clientIdMessage);

		onConnect(client);
	}
	else if (eNewState == k_ESteamNetworkingConnectionState_None) {
		// nothing important, ignore
	}
	else {
		// Unhandled state change
		static const std::string stateAsString[] = {
			"None",
			"Connecting",
			"FindingRoute",
			"Connected",
			"ClosedByPeer",
			"ProblemDetectedLocally"
		};
		ErrorLogger::logWarning("Unhandled Connection Status Change: " + stateAsString[(int)eOldState] + " -> " + stateAsString[(int)eNewState]);
	}
}

void Network::update(double dt)
{
	// Remove disconnected clients.
	// Has already been reported as disconnected.
	for (int i = (int)m_clients.size() - 1; i >= 0; i--) // backwards loop
	{
		if (!m_clients[i]->isConnected()) {
			m_clients.erase(m_clients.begin() + i);
		}
	}

	// distribute messages
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		int id;
		DataStream packet;
		while (m_clients[i]->receive(id, packet)) {
			onMessage(m_clients[i], id, packet);
		}
	}

	if (ImGui::Begin("Network Stats")) {
		imguiNetworkStats();
	}
	ImGui::End();
}

void Network::disconnectAll()
{
	for (int i = (int)m_clients.size() - 1; i >= 0; i--) // backwards loop
		m_clients[i]->disconnect();
}

bool Network::initialize()
{
	// SteamAPI setup
	if (!SteamGameServer_Init(INADDR_ANY, SERVER_PORT, SERVER_PORT + 1, EServerMode::eServerModeAuthenticationAndSecure, SERVER_VERSION))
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
	addr.SetIPv4(INADDR_ANY, SERVER_PORT); // binds to local port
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

void Network::imguiNetworkStats()
{
	ImGui::Text("Clients: %i", m_clients.size());
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		std::string cstr = "Client " + std::to_string(m_clients[i]->getId());
		if (ImGui::TreeNodeEx(cstr.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
			SteamNetConnectionRealTimeStatus_t rts;
			EResult res = SteamGameServerNetworkingSockets()->GetConnectionRealTimeStatus(m_clients[i]->getConnectionHandle(), &rts, 0, nullptr);
			if (res == EResult::k_EResultOK) {
				ImGui::Text("State                          : %i", rts.m_eState);
				ImGui::Text("Ping                           : %i ms", rts.m_nPing);
				ImGui::Text("Packets In (packets/s)         : %.2f", rts.m_flInPacketsPerSec);
				ImGui::Text("Bytes In (B/s)                 : %s", prettyPrintBytes(rts.m_flInBytesPerSec).c_str());
				ImGui::Text("Packets Out (packets/s)        : %.2f", rts.m_flOutPacketsPerSec);
				ImGui::Text("Bytes Out (B/s)                : %s", prettyPrintBytes(rts.m_flOutBytesPerSec).c_str());
				ImGui::Text("Max Send Rate (B/s)            : %s", prettyPrintBytes((float)rts.m_nSendRateBytesPerSecond).c_str());
				ImGui::Text("Queue Time                     : %.2f sec", double(rts.m_usecQueueTime / 1000) / 1000.); // only works with one lane!
				ImGui::Text("Pending (Unreliable + Reliable): %s + %s", prettyPrintBytes((float)rts.m_cbPendingUnreliable).c_str(), prettyPrintBytes((float)rts.m_cbPendingReliable).c_str());
				ImGui::Text("Acknowledgement Queue          : %s", prettyPrintBytes((float)rts.m_cbSentUnackedReliable).c_str());
				ImGui::Text("Connection Quality (Local)     : %i%%", int(rts.m_flConnectionQualityLocal * 100));
				ImGui::Text("Connection Quality (Remote)    : %i%%", int(rts.m_flConnectionQualityRemote * 100));
			}
			else if (res == EResult::k_EResultNoConnection) {
				ImGui::Text("No Connection!");
			}
			ImGui::TreePop();
		}
	}
}

Network::Network()
{
}

Network::~Network()
{
}
