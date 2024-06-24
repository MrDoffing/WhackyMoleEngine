#include "pch.h"
#include "ServerManagerP2P.h"

bool ServerManagerP2P::findClient(CSteamID clientId, std::shared_ptr<ClientConnection>& client) const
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

bool ServerManagerP2P::findClient(HSteamNetConnection hConnHandle, std::shared_ptr<ClientConnection>& client) const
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

std::string ServerManagerP2P::prettyPrintBytes(float bytes)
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

void ServerManagerP2P::onNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t* pCallback)
{
	/// Connection handle
	HSteamNetConnection hConn = pCallback->m_hConn;

	/// Full connection info
	SteamNetConnectionInfo_t info = pCallback->m_info;
	/// Previous state.  (Current state is in m_info.m_eState)
	ESteamNetworkingConnectionState eOldState = pCallback->m_eOldState;
	ESteamNetworkingConnectionState eNewState = info.m_eState;

	LOG_MESSAGE("Connection " + std::to_string(pCallback->m_hConn) + " changed to state " + std::to_string(eNewState));

	// Check if a client has connected
	if (info.m_hListenSocket &&
		eOldState == k_ESteamNetworkingConnectionState_None &&
		eNewState == k_ESteamNetworkingConnectionState_Connecting) {

		// Found one.  "Accept" the connection.
		EResult res = SteamNetworkingSockets()->AcceptConnection(hConn);
		if (res != k_EResultOK)
		{
			LOG_WARNING("Accept connection failed. Code: " + std::to_string(info.m_eEndReason));
			SteamNetworkingSockets()->CloseConnection(hConn, k_ESteamNetConnectionEnd_AppException_Generic, "Failed to accept connection", false);
		}
	}
	// Check if a client has disconnected
	else if (eOldState == k_ESteamNetworkingConnectionState_Connecting &&
		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// Handle disconnect
		std::shared_ptr<ClientConnection> client;
		if (findClient(hConn, client)) {
			LOG_MESSAGE("Client connection failed. Code: " + std::to_string(info.m_eEndReason));
			client->disconnect();
		}
	}
	else if (eOldState == k_ESteamNetworkingConnectionState_Connected &&
		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// Handle disconnect
		std::shared_ptr<ClientConnection> client;
		if (findClient(hConn, client)) {
			LOG_MESSAGE("Client connection closed. Code: " + std::to_string(info.m_eEndReason));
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
			LOG_WARNING("Client connection failed. Code: " + std::to_string(info.m_eEndReason));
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
			LOG_WARNING("Client connection closed. Code: " + std::to_string(info.m_eEndReason));
			onDisconnect(client);
			client->disconnect();
		}
	}
	// Check if client has connected successfully
	else if ((eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_FindingRoute) &&
		eNewState == k_ESteamNetworkingConnectionState_Connected)
	{
		CSteamID id = info.m_identityRemote.GetSteamID();
		std::shared_ptr<ClientConnection> client = std::make_shared<ClientConnection>(id, hConn);
		m_clients.push_back(client);
		LOG_MESSAGE("Client connected. SteamID: " + std::to_string(id.ConvertToUint64()) + " ClientID: " + std::to_string(client->getId()));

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
		LOG_WARNING("Unhandled Connection Status Change: " + stateAsString[(int)eOldState] + " -> " + stateAsString[(int)eNewState]);
	}
}

void ServerManagerP2P::update(double dt)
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

void ServerManagerP2P::disconnectAll()
{
	for (int i = (int)m_clients.size() - 1; i >= 0; i--) // backwards loop
		m_clients[i]->disconnect();
}

bool ServerManagerP2P::initialize()
{
	// Initialize the peer to peer connection process.
	SteamNetworkingUtils()->InitRelayNetworkAccess(); // TODO move to earlier place. Not useful to call this late.

	SteamNetworkingIPAddr addr;
	addr.SetIPv4(INADDR_ANY, SERVER_PORT); // binds to local port
	m_hListener = SteamNetworkingSockets()->CreateListenSocketP2P(0, 0, nullptr);
	return true;
}

void ServerManagerP2P::shutdown()
{
	disconnectAll();

	SteamNetworkingSockets()->CloseListenSocket(m_hListener);
	m_hListener = k_HSteamListenSocket_Invalid;

	//SteamGameServer()->LogOff();

	// Shutdown the SteamAPI
	//SteamGameServer_Shutdown();
}

void ServerManagerP2P::imguiNetworkStats()
{
	ImGui::Text("Clients: %i", m_clients.size());
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		std::string cstr = "Client " + std::to_string(m_clients[i]->getId());
		if (ImGui::TreeNodeEx(cstr.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
			SteamNetConnectionRealTimeStatus_t rts;
			EResult res = SteamNetworkingSockets()->GetConnectionRealTimeStatus(m_clients[i]->getConnectionHandle(), &rts, 0, nullptr);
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

ServerManagerP2P::ServerManagerP2P()
{
	initialize();
}

ServerManagerP2P::~ServerManagerP2P()
{
	shutdown();
}
