#pragma once
#include "ClientManagerLocal.h"
#include "EngineClientConnection.h"

class EngineHostAdapter : public ClientManagerLocal, public EngineClientConnection
{
private:
	void onConnect() override { EngineClientConnection::onConnect(); }
	void onConnectAttemptFailure() override { EngineClientConnection::onConnectAttemptFailure(); }
	void onDisconnect() override { EngineClientConnection::onDisconnect(); }
	void onMessage(int id, DataStream packet) override { EngineClientConnection::onMessage(id, packet); }

public:

	EngineHostAdapter() : EngineClientConnection(*this) {}

};