#pragma once
#include "ClientManagerP2P.h"
#include "NetworkIdSystem.h"

#include "isteammatchmaking.h"

class GameClient : public ClientManagerP2P
{
private:
	NetworkIdGenerator m_netIdGen;

private:

	void onConnect() override;
	void onConnectAttemptFailure() override;
	void onDisconnect() override;
	void onMessage(int id, DataStream packet) override;

public:

	NetworkIdGenerator& getNetworkIdGenerator();

};