#include "pch.h"
#include "GameServerConnection.h"
#include "GameplayEvents.h"
#include "Client_ServerConnection.h"
#include "Host_ServerConnection.h"
#include "NetworkUtility.h"

void GameServerConnection::onConnect()
{
	ErrorLogger::log("Connected to server!");
}

void GameServerConnection::onConnectAttemptFailure()
{
	ErrorLogger::logWarning("Failed to connect to server!");
}

void GameServerConnection::onDisconnect()
{
	ErrorLogger::log("Disconnected from server!");
}

void GameServerConnection::onMessage(int id, DataStream receivedMessage)
{
	ServerToClient::Message msgType = static_cast<ServerToClient::Message>(id);
	switch (msgType)
	{
	case ServerToClient::Message::AllocNetworkRangeId:
		NetworkRangeID netRangeId;
		receivedMessage >> netRangeId;
		m_netIdGen.initialize(netRangeId);
		break;
	case ServerToClient::Message::PlayerDisconnected: {
		ClientID clientId;
		receivedMessage >> clientId;
		PlayerDisconnectedEvent ev;
		ev.clientId = clientId;
		ev.dispatch();
		break;
	}
	case ServerToClient::Message::StartMatch: {
		StartMatchEvent event;
		event.dispatch();
		break;
	}
	case ServerToClient::Message::GeneralBroadcast: {
		// read packet
		NetworkObjectAllocation::Enum allocationType;
		{
			UINT32 temp;
			receivedMessage >> temp;
			allocationType = (NetworkObjectAllocation::Enum)temp;
		}
		NetworkID networkID;
		receivedMessage >> networkID;

		if (networkID != NETWORK_ID_NULL) {
			// add message to storage
			if (allocationType == NetworkObjectAllocation::Dynamic) {
				auto objMessages = std::find_if(m_objectMessages.begin(), m_objectMessages.end(),
					[&](std::shared_ptr<GameServerConnection::ObjectMessages>& obj) {
						return obj->m_networkID == networkID;
					});
				if (objMessages == m_objectMessages.end())
				{
					m_objectMessages.push_back(std::make_shared<ObjectMessages>(networkID));
					objMessages = m_objectMessages.end() - 1;
				}
				objMessages->get()->m_messageQueue.push(std::move(receivedMessage));
			}
			else if (allocationType == NetworkObjectAllocation::Static) {
				// Check if valid
				if (networkID < m_staticObjectMessageQueue.size()) {
					// Add message to storage
					ObjectMessages& objMessages = m_staticObjectMessageQueue[networkID];
					objMessages.m_messageQueue.push(std::move(receivedMessage));
				}
				else {
					ErrorLogger::log("Received out of range static network id: " + std::to_string(networkID));
				}
			}
			else {
				ErrorLogger::log("Received out of range network object allocation type: " + std::to_string(allocationType));
			}
		}
		break;
	}
	case ServerToClient::Message::SyncTerrainDestruction: {
		NetShared::TerrainDestruction data;
		receivedMessage >> data;
		Event_TerrainDestruction ev;
		ev.position = data.position;
		ev.radius = data.radius;
		ev.destructionCause = (UINT8)data.destructionCause;
		ev.dispatch();
		break;
	}
	default:
		ErrorLogger::log("Unhandled packet received with id: " + std::to_string(id));
		break;
	}
}

NetworkIdGenerator& GameServerConnection::getNetworkIdGenerator()
{
	return m_netIdGen;
}

std::queue<DataStream>* GameServerConnection::getObjectMessageQueue(NetworkID networkID, NetworkObjectAllocation::Enum allocationType)
{
	std::queue<DataStream>* retPtr = nullptr;
	if (networkID != NETWORK_ID_NULL) {
		switch (allocationType)
		{
		case NetworkObjectAllocation::Dynamic:
			for (size_t i = 0; i < m_objectMessages.size(); i++) {
				if (m_objectMessages[i]->m_networkID == networkID) {
					retPtr = &m_objectMessages[i]->m_messageQueue;
					break;
				}
			}
			break;
		case NetworkObjectAllocation::Static:
			if (networkID < m_staticObjectMessageQueue.size())
				retPtr = &m_staticObjectMessageQueue[networkID].m_messageQueue;
			break;
		}
	}
	return retPtr;
}

GameServerConnection::GameServerConnection(bool isHost)
{
	if(isHost)
		m_serverConnection = std::make_unique<Host_ServerConnection>(*this);
	else
		m_serverConnection = std::make_unique<Client_ServerConnection>(*this);
}
