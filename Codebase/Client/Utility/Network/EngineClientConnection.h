#pragma once
#include "ClientManagerP2P.h"
#include "NetworkIdSystem.h"
#include "I_ClientManager.h"

#include "isteammatchmaking.h"

class EngineClientConnection
{
private:
	I_ClientManager& m_clientManager;

	NetworkIdGenerator m_netIdGen;

	// General broadcast messages
	struct ObjectMessages {
		NetworkID m_networkID = NETWORK_ID_NULL;
		std::queue<DataStream> m_messageQueue;
		ObjectMessages(NetworkID networkID = NETWORK_ID_NULL) : m_networkID(networkID) {}
	};
	std::vector<std::shared_ptr<ObjectMessages>> m_objectMessages;

	// Scene Messages
	std::queue<DataStream> m_sceneMessageQueue;

protected:

	void onConnect();
	void onConnectAttemptFailure();
	void onDisconnect();
	void onMessage(int id, DataStream packet);

public:

	NetworkIdGenerator& getNetworkIdGenerator();

	std::queue<DataStream>* getObjectMessageQueue(NetworkID networkID);
	std::queue<DataStream>& getSceneMessageQueue();

	EngineClientConnection(I_ClientManager& clientManager);
};