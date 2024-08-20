#pragma once
#include "ClientManagerP2P.h"
#include "EngineClientConnection.h"

class EngineClientAdapter : public ClientManagerP2P, public EngineClientConnection
{
private:
	void onConnect() override { EngineClientConnection::onConnect(); }
	void onConnectAttemptFailure() override { EngineClientConnection::onConnectAttemptFailure(); }
	void onDisconnect() override { EngineClientConnection::onDisconnect(); }
	void onMessage(int id, DataStream packet) override { EngineClientConnection::onMessage(id, packet); }

public:

	EngineClientAdapter() : EngineClientConnection(*this) {}

};