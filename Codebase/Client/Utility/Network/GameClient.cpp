#include "pch.h"
#include "GameClient.h"
#include "ErrorLogger.h"
#include "GameplayEvents.h"

void GameClient::onConnect()
{
	LOG_MESSAGE("Connected to server!");
}

void GameClient::onConnectAttemptFailure()
{
	LOG_WARNING("Failed to connect to server!");
}

void GameClient::onDisconnect()
{
	LOG_MESSAGE("Disconnected from server!");
}

void GameClient::onMessage(int id, DataStream packet)
{
	ServerToClient::Message msgType = static_cast<ServerToClient::Message>(id);
	switch (msgType)
	{
	case ServerToClient::Message::AllocNetworkRangeId:
		NetworkRangeID netRangeId;
		packet >> netRangeId;
		m_netIdGen.initialize(netRangeId);
		break;
	case ServerToClient::Message::StartMatch: {
		StartMatchEvent event;
		event.dispatch();
		break;
	}
	default:
		break;
	}
}

NetworkIdGenerator& GameClient::getNetworkIdGenerator()
{
	return m_netIdGen;
}
