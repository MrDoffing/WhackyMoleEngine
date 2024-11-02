#include "pch.h"
#include "Client.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Controls.h"
#include "Events.h"
#include "Settings.h"

Client Client::m_this;

Client::Client()
{
}

Client::~Client()
{
}

Client* Client::getInstance()
{
	return &m_this;
}

void Client::imguiProperties()
{
	ImGui::BulletText("Player: %i", getClientId());
	ImGui::BulletText("Name: %s", getName());
}

std::string Client::getName() const
{
	return std::string(SteamFriends()->GetPersonaName());
}

const NetShared::LobbySettings& Client::getLobbySettings() const
{
	return m_lobbyManager.getLobbySettings();
}

void Client::networkInitiate()
{
	bool isHost = m_lobbyManager.isLobbyOwner();
	if (isHost) {
		// initiate server
		m_gameServer = std::make_unique<GameServer>();
		m_gameServer->initialize(); // open listen socket
	}
	// initiate connection
	m_serverConnection = std::make_unique<GameServerConnection>(isHost);
	CSteamID lobbyOwner = m_lobbyManager.getLobbyOwner();
	m_serverConnection->getConnection().connect(lobbyOwner);
}

void Client::networkShutdown()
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

void Client::syncTerrainDestruction(float3 position, float radius, float smoothingDataRange, NetShared::TerrainDestructionCause cause)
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

std::queue<DataStream>* Client::getObjectMessageQueue(NetworkID networkID, NetworkObjectAllocation::Enum allocationType)
{
	if (m_serverConnection)
		return m_serverConnection->getObjectMessageQueue(networkID, allocationType);
	else
		return nullptr;
}

GameConnectionType Client::getGameConnectionType() const
{
	if (m_gameServer)
		return GameConnectionType::Host;
	else if (m_serverConnection)
		return GameConnectionType::Client;
	else
		return GameConnectionType::Offline;
}

DataStream Client::createMessageToServer(ClientToServer::Message id)
{
	DataStream packet;
	packet << (INT32)id;
	return packet;
}

void Client::sendMessageToServer(ClientToServer::Message id, bool reliable)
{
	DataStream packet = createMessageToServer(id);
	sendMessageToServer(packet, reliable);
}

void Client::sendMessageToServer(DataStream& packet, bool reliable)
{
	// Note: host may also send client messages.
	// If host sends a message it is delivered to itself.
	if (m_serverConnection) {
		m_serverConnection->getConnection().send(packet, reliable);
	}
}

DataStream Client::createMessageToClients(ServerToClient::Message id)
{
	DataStream packet;
	packet << (INT32)id;
	return packet;
}

void Client::sendMessageToClients(ServerToClient::Message id, bool reliable)
{
	DataStream packet = createMessageToClients(id);
	sendMessageToClients(packet, reliable);
}

void Client::sendMessageToClients(DataStream& packet, bool reliable)
{
	if (m_gameServer) {
		m_gameServer->broadcast(packet, reliable);
	}
	else if (m_serverConnection) {
		LOG_MESSAGE("Client tried sending host message!");
	}
}

void Client::sendMessageToSelf(DataStream& packet)
{
	if (m_serverConnection)
		m_serverConnection->getConnection().onMessage_selfInvoke(std::move(packet));
}

GameServer* Client::getGameServer()
{
	return getInstance()->m_gameServer.get();
}

ClientID Client::getClientId() const
{
	if (m_gameState == ClientGameState::offline)
		return 1; // if offline, then host player reserves 1
	else if (m_serverConnection)
		return m_serverConnection->getConnection().getClientId();
	else
		return CLIENT_ID_NULL;
}

CSteamID Client::getSteamId() const
{
	return SteamUser()->GetSteamID();
}

NetworkID Client::generateNetworkId()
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

void Client::freeNetworkId(NetworkID networkId)
{
	if (getGameConnectionType() != GameConnectionType::Offline) {
		if (m_serverConnection)
			m_serverConnection->getNetworkIdGenerator().freeId(networkId);
	}
}

void Client::update(double dt)
{
	m_lobbyManager.update(dt);
	if (m_gameState == ClientGameState::lobbyList) {
		bool inLobby = m_lobbyManager.isInLobby();
		if (inLobby) {
			m_gameState = ClientGameState::lobby;
		}
	}

	if (m_gameServer)
		m_gameServer->update(dt);
	if (m_serverConnection)
		m_serverConnection->getConnection().update(dt);
}

const PlayerLoadoutInfo& Client::getPlayerLoadoutInfo() const
{
	return m_playerLoadoutInfo;
}

PlayerLoadoutInfo& Client::getPlayerLoadoutInfo()
{
	return m_playerLoadoutInfo;
}

void Client::doneLoadingMap()
{
	sendMessageToServer(ClientToServer::Message::LoadedGame);
}

void Client::joinLobby(CLobbyID lobbyId)
{
	m_lobbyManager.joinLobby(lobbyId);
}

void Client::leaveLobby()
{
	m_lobbyManager.leaveLobby();
}

void Client::createLobby(const NetShared::LobbyCreationInfo& lobbyCreationInfo)
{
	m_lobbyManager.createLobby(lobbyCreationInfo);
}