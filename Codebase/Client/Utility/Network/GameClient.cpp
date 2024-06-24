#include "pch.h"
#include "GameClient.h"
#include "ErrorLogger.h"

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
}
