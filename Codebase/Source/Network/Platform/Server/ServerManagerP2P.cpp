#include "pch.h"
#include "ServerManagerP2P.h"
#include "ClientConnection.h"
#include "HostConnection.h"
#include "BotConnection.h"
#include "NetworkHelper.h"

bool ServerManagerP2P::findClient(CSteamID clientId, std::shared_ptr<I_Connection>& client) const
{
	uint64_t targetClientId = clientId.ConvertToUint64();
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients[i]->getClientId() == targetClientId) {
			client = m_clients[i];
			return true;
		}
	}
	return false;
}

bool ServerManagerP2P::findClient(HSteamNetConnection hConnHandle, std::shared_ptr<I_Connection>& client) const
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

void ServerManagerP2P::addClient(std::shared_ptr<I_Connection> client)
{
	m_clients.push_back(client);
	ErrorLogger::log("Client connected. SteamID: " + std::to_string(client->getSteamId().ConvertToUint64()));

	// Send clientId to player
	const int clientIdMessageId = -1;
	client->send(clientIdMessageId, client->getClientId());

	onConnect(client);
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

CSteamID ServerManagerP2P::getSteamId() const
{
	return m_steamId;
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

	ErrorLogger::log("Connection " + std::to_string(pCallback->m_hConn) + " changed to state " + asString(eNewState));

	// Check if a client has connected
	if (info.m_hListenSocket &&
		eOldState == k_ESteamNetworkingConnectionState_None &&
		eNewState == k_ESteamNetworkingConnectionState_Connecting) {

		// Found one.  "Accept" the connection.
		EResult res = SteamNetworkingSockets()->AcceptConnection(hConn);
		if (res != k_EResultOK)
		{
			ErrorLogger::logWarning("Accept connection failed. Code: " + std::to_string(info.m_eEndReason));
			SteamNetworkingSockets()->CloseConnection(hConn, k_ESteamNetConnectionEnd_AppException_Generic, "Failed to accept connection", false);
		}
	}
	// Check if a client has disconnected
	else if ((eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_FindingRoute) &&
		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// Handle disconnect
		std::shared_ptr<I_Connection> client;
		if (findClient(hConn, client)) {
			ErrorLogger::log("Client connection failed. Code: " + std::to_string(info.m_eEndReason));
			client->disconnect();
		}
	}
	else if (eOldState == k_ESteamNetworkingConnectionState_Connected &&
		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// Handle disconnect
		std::shared_ptr<I_Connection> client;
		if (findClient(hConn, client)) {
			ErrorLogger::log("Client connection closed. Code: " + std::to_string(info.m_eEndReason));
			onDisconnect(client);
			client->disconnect();
		}
	}
	// Check if a client has disconnected
	else if ((eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_FindingRoute) &&
		eNewState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
	{
		// Handle disconnect
		std::shared_ptr<I_Connection> client;
		if (findClient(hConn, client)) {
			ErrorLogger::logWarning("Client connection failed. Code: " + std::to_string(info.m_eEndReason));
			client->disconnect();
		}
	}
	// Check if a client has disconnected
	else if (eOldState == k_ESteamNetworkingConnectionState_Connected &&
		eNewState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
	{
		// Handle disconnect
		std::shared_ptr<I_Connection> client;
		if (findClient(hConn, client)) {
			ErrorLogger::logWarning("Client connection closed. Code: " + std::to_string(info.m_eEndReason));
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
		addClient(client);
	}
	else if (eNewState == k_ESteamNetworkingConnectionState_None) {
		// nothing important, ignore
	}
	else {
		// Unhandled state change
		ErrorLogger::logWarning("Unhandled Connection Status Change: " + asString(eOldState) + " -> " + asString(eNewState));
	}
}

void ServerManagerP2P::update(float dt)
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
}

void ServerManagerP2P::disconnectAll()
{
	for (int i = (int)m_clients.size() - 1; i >= 0; i--) { // backwards loop
		if (m_clients[i]->isConnected()) {
			onDisconnect(m_clients[i]);
			m_clients[i]->disconnect();
		}
	}
}

bool ServerManagerP2P::initialize()
{
	if (!m_isInitialized) {
		m_isInitialized = true;
		// Initialize the peer to peer connection process.
		if (SteamNetworkingUtils())
			SteamNetworkingUtils()->InitRelayNetworkAccess(); // TODO move to earlier place. Not useful to call this late.

		m_steamId = (SteamUser() ? SteamUser()->GetSteamID() : k_steamIDNil);

		// Setup listen socket
		SteamNetworkingIPAddr addr;
		addr.SetIPv4(INADDR_ANY, SERVER_PORT); // binds to local port
		if (SteamNetworkingSockets())
			m_hListener = SteamNetworkingSockets()->CreateListenSocketP2P(0, 0, nullptr);

		// create host connection
		std::shared_ptr<HostConnection> hostConnection = std::make_shared<HostConnection>(m_steamId);
		addClient(hostConnection);
	}
	return true;
}

void ServerManagerP2P::shutdown()
{
	if (m_isInitialized) {
		m_isInitialized = false;

		disconnectAll();

		if (SteamNetworkingSockets() != nullptr)
			SteamNetworkingSockets()->CloseListenSocket(m_hListener);
		m_hListener = k_HSteamListenSocket_Invalid;

		//SteamGameServer()->LogOff();

		// Shutdown the SteamAPI
		//SteamGameServer_Shutdown();
	}
}

void ServerManagerP2P::addBot()
{
	// create host connection
	CSteamID steamId = k_steamIDNil;
	std::shared_ptr<BotConnection> botConnection = std::make_shared<BotConnection>(steamId);
	addClient(botConnection);
}

void ServerManagerP2P::imguiNetworkStats()
{
	ImGui::Text("Clients: %i", m_clients.size());
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		std::string personaName = std::string(SteamFriends()->GetFriendPersonaName(m_clients[i]->getSteamId()));
		std::string cstr = "SteamId " + std::to_string(m_clients[i]->getSteamId().ConvertToUint64()) + " (" + personaName + ")";
		if (ImGui::TreeNodeEx(cstr.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Text("ClientId: %s", std::to_string(m_clients[i]->getClientId()).c_str());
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

DataStream ServerManagerP2P::createMessage(int id)
{
	DataStream packet;
	packet << id;
	return packet;
}

void ServerManagerP2P::broadcast(DataStream& packet, bool reliable)
{
	for (size_t i = 0; i < m_clients.size(); i++)
		m_clients[i]->send(packet, reliable);
}

void ServerManagerP2P::broadcast(int id, bool reliable)
{
	DataStream packet;
	packet << id;
	broadcast(packet, reliable);
}

ServerManagerP2P::ServerManagerP2P()
{

}

ServerManagerP2P::~ServerManagerP2P()
{

}
