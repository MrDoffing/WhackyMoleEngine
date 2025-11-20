#include "pch.h"
#include "Network.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"
#include "Events.h"
#include "Settings.h"
#include "isteamapps.h"

Network Network::m_this;

Network::Network()
{
}

Network::~Network()
{
}

Network* Network::getInstance()
{
	return &m_this;
}

std::string Network::getName() const
{
	if (SteamFriends())
		return std::string(SteamFriends()->GetPersonaName());
	else
		return "Local Player";
}

void Network::networkInitiate()
{
	if (m_lobbyManager.getType() == LobbyMatchType::None) {
		ErrorLogger::logWarning("Tried to initiate server with invalid lobby type!");
		return;
	}

	I_LobbyMatchCom& lobbyCom = m_lobbyManager.getLobby();
	bool isHost = lobbyCom.isLobbyOwner();
	if (isHost) {
		// initiate server
		m_gameServer = std::make_unique<GameServer>(); // opens listen socket
		m_gameServer->initialize(); // open listen socket

		// add bots
		std::vector<LobbyPlayerInfo> players = lobbyCom.getLobbyPlayers();
		for (auto player : players)
		{
			if (player.m_isBot) {
				m_gameServer->addBot(); // will simulate as if bots are connecting to server
			}
		}
	}
	// initiate connection
	m_serverConnection = std::make_unique<GameServerConnection>(isHost);
	CSteamID lobbyOwner = lobbyCom.getLobbyOwner();
	m_serverConnection->getConnection().connect(lobbyOwner);
}

void Network::networkShutdown()
{
	if (m_gameServer) {
		m_gameServer->shutdown();
		m_gameServer.reset();
	}
	if (m_serverConnection) {
		m_serverConnection->getConnection().disconnect();
		m_serverConnection.reset();
	}
}

void Network::imguiNetworkStats()
{
	ImGui::Text("SteamId: %s", std::to_string(getSteamId().ConvertToUint64()).c_str());
	ImGui::Text("Name: %s", getName());
	ImGui::Text("ClientId: %i", getClientId());
	if (m_gameServer && ImGui::TreeNode("Server")) {
		m_gameServer->imguiNetworkStats();

		ImGui::TreePop();
	}
	if (m_serverConnection && ImGui::TreeNode("Server Connection")) {
		m_serverConnection->getConnection().imguiNetworkStats();
		ImGui::TreePop();
	}

}

void Network::syncTerrainDestruction(float3 position, float radius, float smoothingDataRange, NetShared::TerrainDestructionCause cause)
{
	NetShared::TerrainDestruction data;
	data.position = position;
	data.radius = radius;
	data.smoothingDataRange = smoothingDataRange;
	data.destructionCause = cause;
	DataStream message = createMessageToServer(ClientToServer::Message::Forward);
	message << ServerToClient::Message::SyncTerrainDestruction;
	message << data;
	sendMessageToServer(message);
}

bool Network::userOwnsApp_DreadlineNetQuota() const
{
	if (SteamApps()) {
		AppId_t app = 3576880; // DreadlineNetQuota AppId
		return SteamApps()->BIsAppInstalled(app);
	}
	return false;
}

bool Network::userOwnsApp(AppId_t appId) const
{
	if (SteamApps()) {
		return SteamApps()->BIsAppInstalled(appId);
	}
	return false;
}

std::queue<DataStream>* Network::getObjectMessageQueue(NetworkID networkID, NetworkObjectAllocation::Enum allocationType)
{
	if (m_serverConnection)
		return m_serverConnection->getObjectMessageQueue(networkID, allocationType);
	else
		return nullptr;
}

GameConnectionType Network::getGameConnectionType() const
{
	if (m_gameServer)
		return GameConnectionType::Host;
	else if (m_serverConnection)
		return GameConnectionType::Client;
	else
		return GameConnectionType::Offline;
}

DataStream Network::createMessageToServer(ClientToServer::Message id)
{
	DataStream packet;
	packet << (INT32)id;
	return packet;
}

void Network::sendMessageToServer(ClientToServer::Message id, bool reliable)
{
	DataStream packet = createMessageToServer(id);
	sendMessageToServer(packet, reliable);
}

void Network::sendMessageToServer(DataStream& packet, bool reliable)
{
	// Note: host may also send client messages.
	// If host sends a message it is delivered to itself.
	if (m_serverConnection) {
		m_serverConnection->getConnection().send(packet, reliable);
	}
}

DataStream Network::createMessageToClients(ServerToClient::Message id)
{
	DataStream packet;
	packet << (INT32)id;
	return packet;
}

void Network::sendMessageToClients(ServerToClient::Message id, bool reliable)
{
	DataStream packet = createMessageToClients(id);
	sendMessageToClients(packet, reliable);
}

void Network::sendMessageToClients(DataStream& packet, bool reliable)
{
	if (m_gameServer) {
		m_gameServer->broadcast(packet, reliable);
	}
	else if (m_serverConnection) {
		ErrorLogger::log("Client tried sending host message!");
	}
}

void Network::sendMessageToSelf(DataStream& packet)
{
	if (m_serverConnection)
		m_serverConnection->getConnection().onMessage_selfInvoke(std::move(packet));
}

GameServer* Network::getGameServer()
{
	return getInstance()->m_gameServer.get();
}

ClientID Network::getClientId() const
{
	if (getGameConnectionType() == GameConnectionType::Offline)
		return 1; // if offline, then host player reserves 1
	else if (m_serverConnection)
		return m_serverConnection->getConnection().getClientId();
	else {
		ErrorLogger::logError("Network in online mode but no connection to a server. Returning null ClientId!");
		return CLIENT_ID_NULL;
	}
}

CSteamID Network::getSteamId() const
{
	if (SteamUser())
		return SteamUser()->GetSteamID();
	else
		return k_steamIDNil;
}

NetworkID Network::generateNetworkId()
{
	if (getGameConnectionType() != GameConnectionType::Offline) {
		if (m_serverConnection)
			return m_serverConnection->getNetworkIdGenerator().allocId();
		else
			return NETWORK_ID_NULL;
	}
	else
		return m_netIdGen_local++;
}

void Network::freeNetworkId(NetworkID networkId)
{
	// Reuse of network ids will not be used as it is causing issues with unhandled packets in the message queue.
	// New objects that reuse network ids may take old messages in message queue from previous network id owners and apply it to themself, causing all kinds of problems.
	// This enables the issue of running out of network ids but will probably not happen during a lifetime of a match.
	// I will probably not fix this in the future as reusing network ids doesnt provide with any benefit as of now.
	// /Nathanael

	//if (getGameConnectionType() != GameConnectionType::Offline) {
	//	if (m_serverConnection)
	//		m_serverConnection->getNetworkIdGenerator().freeId(networkId);
	//}
}

void Network::update(float dt)
{
	m_lobbyManager.update(dt);

	m_statsManager.update(dt);

	if (m_gameServer)
		m_gameServer->update(dt);
	if (m_serverConnection) {
		m_serverConnection->getConnection().update(dt);
	}

	// Handle server connection shutdown
	if (m_serverConnection) {
		if (!m_serverConnection->getConnection().isConnected() && !m_serverConnection->getConnection().isConnecting()) {
			// if suddenly disconnected, then shutdown network.
			networkShutdown();
		}
	}
}

const PlayerLoadoutInfo& Network::getPlayerLoadoutInfo() const
{
	return m_playerLoadoutInfo;
}

PlayerLoadoutInfo& Network::getPlayerLoadoutInfo()
{
	return m_playerLoadoutInfo;
}

void Network::doneLoadingMap()
{
	sendMessageToServer(ClientToServer::Message::LoadedGame);
}
