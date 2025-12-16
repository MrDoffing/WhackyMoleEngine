#include "pch.h"
#include "Client_ServerConnection.h"
#include "isteamuser.h"
#include "NetworkHelper.h"

void Client_ServerConnection::connect(CSteamID steamId)
{
	if (m_isConnected || m_connectThread.get() != nullptr)
		return; // already connected or trying to connect. Skip call.

	SteamNetworkingIdentity hostIdentity;
	hostIdentity.SetSteamID(steamId);
	m_hServerConnection = SteamNetworkingSockets()->ConnectP2P(hostIdentity, 0, 0, nullptr);
	ErrorLogger::log("Connecting to server. SteamId: " + std::to_string(steamId.ConvertToUint64()));
	m_isConnecting = true;
}

void Client_ServerConnection::disconnect()
{
	m_isConnected = false;
	m_isConnecting = false;
	onDisconnect();

	ErrorLogger::log("Server connection closed!");
	if (SteamNetworkingSockets() != nullptr)
		SteamNetworkingSockets()->CloseConnection(m_hServerConnection, ESteamNetConnectionEnd::k_ESteamNetConnectionEnd_App_Generic, nullptr, false);
	m_hServerConnection = k_HSteamNetConnection_Invalid;

	m_clientId = CLIENT_ID_NULL;
}

void Client_ServerConnection::update(float dt)
{
	if (m_isConnected) {
		SteamNetworkingMessage_t* msg = nullptr;
		int maxMessages = 1;
		while (SteamNetworkingSockets()->ReceiveMessagesOnConnection(m_hServerConnection, &msg, maxMessages) > 0) {
			DataStream packet;
			packet.append(msg->GetData(), msg->GetSize());

			int id;
			packet >> id;

			if (id == -1) {
				// id reserved for client id
				// set client id
				packet >> m_clientId;
			}
			else {
				onMessage(id, std::move(packet));
			}

			// Release
			msg->Release();
			msg = nullptr;
		}
	}
}

void Client_ServerConnection::onNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t* pCallback)
{
	/// Connection handle
	HSteamNetConnection hConn = pCallback->m_hConn;

	/// Full connection info
	SteamNetConnectionInfo_t info = pCallback->m_info;

	/// Previous state.  (Current state is in m_info.m_eState)
	ESteamNetworkingConnectionState eOldState = pCallback->m_eOldState;
	ESteamNetworkingConnectionState eNewState = info.m_eState;

	ErrorLogger::log("Connection " + std::to_string(pCallback->m_hConn) + " changed to state " + asString(eNewState));

	//-----------------------------------------------------------------------------
	// Triggered when a server rejects our connection (when connecting or connected)
	//-----------------------------------------------------------------------------
	if (eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
	{
		// close the connection with the server
		SteamNetworkingSockets()->CloseConnection(hConn, info.m_eEndReason, nullptr, false);
		m_isConnected = false;
		m_isConnecting = false;
		m_clientId = CLIENT_ID_NULL;
		ErrorLogger::log("Server connection closed (ClosedByPeer). Code: " + std::to_string(info.m_eEndReason));
		if (eOldState == k_ESteamNetworkingConnectionState_Connected)
			onDisconnect();
		else if (eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_FindingRoute)
			onConnectAttemptFailure();
	}
	//-----------------------------------------------------------------------------
	// Triggered if our connection to the server fails
	//-----------------------------------------------------------------------------
	else if (eNewState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
	{
		// failed, error out
		SteamNetworkingSockets()->CloseConnection(hConn, info.m_eEndReason, nullptr, false);
		m_isConnected = false;
		m_isConnecting = false;
		m_clientId = CLIENT_ID_NULL;
		ErrorLogger::log("Server connection closed (ProblemDetectedLocally). Code: " + std::to_string(info.m_eEndReason));
		if (hConn == m_hServerConnection) // should always be true
			m_hServerConnection = k_HSteamNetConnection_Invalid;
		if (eOldState == k_ESteamNetworkingConnectionState_Connected)
			onDisconnect();
		else if (eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_FindingRoute)
			onConnectAttemptFailure();
	}
	//-----------------------------------------------------------------------------
	// Triggered if attempting connecting to server
	//-----------------------------------------------------------------------------
	else if (eNewState == k_ESteamNetworkingConnectionState_Connecting || eNewState == k_ESteamNetworkingConnectionState_FindingRoute) {
		// wait for response
	}
	//-----------------------------------------------------------------------------
	// Triggered if our connection to the server succeeds
	//-----------------------------------------------------------------------------
	else if (eNewState == k_ESteamNetworkingConnectionState_Connected)
	{
		ErrorLogger::log("Connected to server!");
		m_steamId = SteamUser()->GetSteamID();
		m_isConnected = true;
		m_isConnecting = false;
		onConnect();
	}
	else if (eNewState == k_ESteamNetworkingConnectionState_None) {
		// nothing important, ignore
	}
}

bool Client_ServerConnection::isConnected() const
{
	return m_isConnected;
}

bool Client_ServerConnection::isConnecting() const
{
	return m_isConnecting;
}

void Client_ServerConnection::imguiNetworkStats()
{
	SteamNetConnectionRealTimeStatus_t rts;
	EResult res = SteamNetworkingSockets()->GetConnectionRealTimeStatus(m_hServerConnection, &rts, 0, nullptr);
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
}

void Client_ServerConnection::onMessage_selfInvoke(DataStream packet)
{
	int id;
	packet >> id;

	if (id == -1) {
		// id reserved for client id
		// set client id
		// ...
		// Note: self invoke will not allow to overwrite client id!
	}
	else {
		onMessage(id, std::move(packet));
	}
}

std::string Client_ServerConnection::prettyPrintBytes(float bytes)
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

ClientID Client_ServerConnection::getClientId() const
{
	return m_clientId;
}

CSteamID Client_ServerConnection::getSteamId() const
{
	return m_steamId;
}

void Client_ServerConnection::_send(const DataStream& packet, bool reliable)
{
	if (m_hServerConnection == k_HSteamNetConnection_Invalid)
		return;
	if (packet.getDataSize() == 0 || packet.getDataPtr() == nullptr) {
		ErrorLogger::logError("Tried sending empty packet!");
		return;
	}

	int flags = (reliable ? k_nSteamNetworkingSend_Reliable : k_nSteamNetworkingSend_UnreliableNoDelay);
	EResult res = SteamNetworkingSockets()->SendMessageToConnection(m_hServerConnection, packet.getDataPtr(), (uint32)packet.getDataSize(), flags, nullptr);
	switch (res)
	{
	case k_EResultOK:
	case k_EResultIgnored:
		break;
	case k_EResultInvalidParam:
		ErrorLogger::logWarning("Failed sending data to server: Invalid connection handle, or the individual message is too big");
		break;
	case k_EResultInvalidState:
		ErrorLogger::logWarning("Failed sending data to server: Connection is in an invalid state");
		break;
	case k_EResultNoConnection:
		ErrorLogger::logWarning("Failed sending data to server: Connection has ended");
		break;
	case k_EResultLimitExceeded:
		ErrorLogger::logWarning("Failed sending data to server: There was already too much data queued to be sent");
		break;
	default:
		ErrorLogger::logWarning("Failed sending data to server. Code: " + std::to_string(res));
		break;
	}
}