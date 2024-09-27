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

	// Dynamic broadcast messages
	struct ObjectMessages {
		NetworkID m_networkID = NETWORK_ID_NULL;
		std::queue<DataStream> m_messageQueue;
		ObjectMessages(NetworkID networkID = NETWORK_ID_NULL) : m_networkID(networkID) {}
	};
	std::vector<std::shared_ptr<ObjectMessages>> m_objectMessages;

	// Static broadcast messages
	std::array<ObjectMessages, (UINT32)NetworkObjectStaticId::LENGTH> m_staticObjectMessageQueue;

protected:

	void onConnect();
	void onConnectAttemptFailure();
	void onDisconnect();
	void onMessage(int id, DataStream packet);

public:

	NetworkIdGenerator& getNetworkIdGenerator();

	std::queue<DataStream>* getObjectMessageQueue(NetworkID networkID, NetworkObjectAllocation::Enum allocationType);

	EngineClientConnection(I_ClientManager& clientManager);
};