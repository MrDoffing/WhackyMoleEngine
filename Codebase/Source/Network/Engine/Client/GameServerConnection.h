#pragma once
#include "I_ServerConnection.h"
#include "NetworkIdGenerator.h"

class GameServerConnection : public I_ServerConnectionCallback {
private:
	std::unique_ptr<I_ServerConnection> m_serverConnection;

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

private:
	/* I_ServerConnectionCallback Interface */
	void onConnect() override;
	void onConnectAttemptFailure() override;
	void onDisconnect() override;
	void onMessage(int id, DataStream packet) override;

public:
	GameServerConnection(bool isHost);

	I_ServerConnection& getConnection() const { return *m_serverConnection; }

	NetworkIdGenerator& getNetworkIdGenerator();
	std::queue<DataStream>* getObjectMessageQueue(NetworkID networkID, NetworkObjectAllocation::Enum allocationType);
};