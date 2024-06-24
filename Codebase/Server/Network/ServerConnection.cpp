#include "pch.h"
#include "ServerConnection.h"
#include "isteamuser.h"
#include "ErrorLogger.h"

void ServerConnection::connect(CSteamID steamId)
{
	if (m_isConnected || m_connectThread.get() != nullptr)
		return; // already connected or trying to connect. Skip call.

	SteamNetworkingIdentity hostIdentity;
	hostIdentity.SetSteamID(steamId);
	m_hServerConnection = SteamNetworkingSockets()->ConnectP2P(hostIdentity, 0, 0, nullptr);
}

void ServerConnection::disconnect()
{
	m_isConnected = false;
	onDisconnect();

	std::cout << "Server Connection Closed!" << std::endl;
	SteamNetworkingSockets()->CloseConnection(m_hServerConnection, ESteamNetConnectionEnd::k_ESteamNetConnectionEnd_App_Generic, nullptr, false);
	m_hServerConnection = k_HSteamNetConnection_Invalid;

	m_clientId = 0;
}

void ServerConnection::update(double dt)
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

//void ServerConnection::onNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t* pCallback)
//{
//	/*
//	enum ESteamNetworkingConnectionState
//	{
//		k_ESteamNetworkingConnectionState_None = 0,
//		k_ESteamNetworkingConnectionState_Connecting = 1,
//		k_ESteamNetworkingConnectionState_FindingRoute = 2,
//		k_ESteamNetworkingConnectionState_Connected = 3,
//		k_ESteamNetworkingConnectionState_ClosedByPeer = 4,
//		k_ESteamNetworkingConnectionState_ProblemDetectedLocally = 5,
//		k_ESteamNetworkingConnectionState_FinWait = -1,
//		k_ESteamNetworkingConnectionState_Linger = -2,
//		k_ESteamNetworkingConnectionState_Dead = -3,
//		k_ESteamNetworkingConnectionState__Force32Bit = 0x7fffffff
//	};
//	*/
//
//	/// Connection handle
//	HSteamNetConnection hConn = pCallback->m_hConn;
//
//	/// Full connection info
//	SteamNetConnectionInfo_t info = pCallback->m_info;
//
//	/// Previous state.  (Current state is in m_info.m_eState)
//	ESteamNetworkingConnectionState eOldState = pCallback->m_eOldState;
//	ESteamNetworkingConnectionState eNewState = info.m_eState;
//
//	ErrorLogger::log("(ServerConnection::onNetConnectionStatusChanged) Connection " + std::to_string(pCallback->m_hConn) + " changed to state " + std::to_string(eNewState));
//
//	//-----------------------------------------------------------------------------
//	// Triggered when a server rejects our connection (when connecting)
//	//-----------------------------------------------------------------------------
//	if (eOldState == k_ESteamNetworkingConnectionState_Connecting &&
//		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
//	{
//		// close the connection with the server
//		SteamNetworkingSockets()->CloseConnection(hConn, info.m_eEndReason, nullptr, false);
//		std::cout << "Server Connection Closed" << std::endl;
//		onConnectAttemptFailure();
//	}
//	//-----------------------------------------------------------------------------
//	// Triggered when a server rejects our connection (when connected)
//	//-----------------------------------------------------------------------------
//	else if (eOldState == k_ESteamNetworkingConnectionState_Connected &&
//		eNewState == k_ESteamNetworkingConnectionState_ClosedByPeer)
//	{
//		// failed, error out
//		SteamNetworkingSockets()->CloseConnection(hConn, info.m_eEndReason, nullptr, false);
//		std::cout << "Server Connection Closed. Code: " << info.m_eEndReason << std::endl;
//		if (hConn == m_hServerConnection) // should always be true
//			m_hServerConnection = k_HSteamNetConnection_Invalid;
//		onDisconnect();
//	}
//	//-----------------------------------------------------------------------------
//	// Triggered if our connection to the server fails
//	//-----------------------------------------------------------------------------
//	else if ((eOldState == k_ESteamNetworkingConnectionState_Connecting || eOldState == k_ESteamNetworkingConnectionState_Connected) &&
//		eNewState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
//	{
//		// failed, error out
//		SteamNetworkingSockets()->CloseConnection(hConn, info.m_eEndReason, nullptr, false);
//		std::cout << "Server Connection Closed. Code: " << info.m_eEndReason << std::endl;
//		if (hConn == m_hServerConnection) // should always be true
//			m_hServerConnection = k_HSteamNetConnection_Invalid;
//		onDisconnect();
//	}
//	//-----------------------------------------------------------------------------
//	// Triggered if attempting connecting to server
//	//-----------------------------------------------------------------------------
//	else if (eOldState == k_ESteamNetworkingConnectionState_None &&
//		info.m_eState == k_ESteamNetworkingConnectionState_Connecting) {
//		// wait for response
//	}
//	//-----------------------------------------------------------------------------
//	// Triggered if our connection to the server succeeds
//	//-----------------------------------------------------------------------------
//	else if (eOldState == k_ESteamNetworkingConnectionState_Connecting &&
//		eNewState == k_ESteamNetworkingConnectionState_Connected)
//	{
//		std::cout << "Connected To Server!" << std::endl;
//		m_steamId = SteamUser()->GetSteamID();
//		m_isConnected = true;
//		onConnect();
//	}
//	else if (eNewState == k_ESteamNetworkingConnectionState_None) {
//		// nothing important, ignore
//	}
//	else {
//		// Unhandled state change
//		static const std::string stateAsString[] = {
//			"None",
//			"Connecting",
//			"FindingRoute",
//			"Connected",
//			"ClosedByPeer",
//			"ProblemDetectedLocally"
//		};
//		ErrorLogger::logWarning("Unhandled Connection Status Change: " + stateAsString[(int)eOldState] + " -> " + stateAsString[(int)eNewState]);
//	}
//}

bool ServerConnection::isConnected() const
{
	return m_isConnected;
}

void ServerConnection::onMessage_selfInvoke(DataStream packet)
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

void ServerConnection::imguiNetworkStats()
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

ServerConnection::ServerConnection()
{

}

ServerConnection::~ServerConnection()
{

}

std::string ServerConnection::prettyPrintBytes(float bytes)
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

ClientID ServerConnection::getClientId() const
{
	return m_clientId;
}

DataStream ServerConnection::createMessage(int id)
{
	DataStream packet;
	packet << id;
	return packet;
}

void ServerConnection::send(DataStream& packet, bool reliable)
{
	if (m_hServerConnection == k_HSteamNetConnection_Invalid)
		return;

	int flags = (reliable ? k_nSteamNetworkingSend_Reliable : k_nSteamNetworkingSend_UnreliableNoDelay);
	EResult res = SteamNetworkingSockets()->SendMessageToConnection(m_hServerConnection, packet.getDataPtr(), (uint32)packet.getDataSize(), flags, nullptr);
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

void ServerConnection::send(int id, bool reliable)
{
	DataStream packet = createMessage(id);
	send(packet, reliable);
}
