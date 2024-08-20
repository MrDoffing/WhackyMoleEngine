#include "pch.h"
#include "EngineClientConnection.h"
#include "ErrorLogger.h"
#include "GameplayEvents.h"

void EngineClientConnection::onConnect()
{
	LOG_MESSAGE("Connected to server!");
}

void EngineClientConnection::onConnectAttemptFailure()
{
	LOG_WARNING("Failed to connect to server!");
}

void EngineClientConnection::onDisconnect()
{
	LOG_MESSAGE("Disconnected from server!");
}

void EngineClientConnection::onMessage(int id, DataStream receivedMessage)
{
	ServerToClient::Message msgType = static_cast<ServerToClient::Message>(id);
	switch (msgType)
	{
	case ServerToClient::Message::AllocNetworkRangeId:
		NetworkRangeID netRangeId;
		receivedMessage >> netRangeId;
		m_netIdGen.initialize(netRangeId);
		break;
	case ServerToClient::Message::StartMatch: {
		StartMatchEvent event;
		event.dispatch();
		break;
	}
	case ServerToClient::Message::GeneralBroadcast: {
		// read packet
		NetworkID networkID;
		receivedMessage >> networkID;

		// add message to storage
		auto objMessages = std::find_if(m_objectMessages.begin(), m_objectMessages.end(),
			[&](std::shared_ptr<EngineClientConnection::ObjectMessages>& obj) {
				return obj->m_networkID == networkID;
			});
		if (objMessages == m_objectMessages.end())
		{
			m_objectMessages.push_back(std::make_shared<ObjectMessages>(networkID));
			objMessages = m_objectMessages.end() - 1;
		}
		objMessages->get()->m_messageQueue.push(std::move(receivedMessage));
		break;
	}
	case ServerToClient::Message::SceneBroadcast: {
		// store message
		m_sceneMessageQueue.push(std::move(receivedMessage));
		break;
	}

	default:
		LOG_MESSAGE("Unhandled packet received with id: " + std::to_string(id));
		break;
	}
}

NetworkIdGenerator& EngineClientConnection::getNetworkIdGenerator()
{
	return m_netIdGen;
}

std::queue<DataStream>* EngineClientConnection::getObjectMessageQueue(NetworkID networkID)
{
	for (size_t i = 0; i < m_objectMessages.size(); i++)
		if (m_objectMessages[i]->m_networkID == networkID)
			return &m_objectMessages[i]->m_messageQueue;
	return nullptr;
}

std::queue<DataStream>& EngineClientConnection::getSceneMessageQueue()
{
	return m_sceneMessageQueue;
}

EngineClientConnection::EngineClientConnection(I_ClientManager& clientManager) :
	m_clientManager(clientManager)
{
}
