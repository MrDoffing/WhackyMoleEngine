#pragma once
#include "DataStream.h"
#include "NetworkIdSystemDefines.h"

typedef DataStream ObjectPacket;

class NetworkObjectIdentifier {
public:
	enum NetworkClass {
		NOT_Worm
	};
private:

	NetworkID m_networkID = NETWORK_ID_NULL;
	bool m_isHost = false;

protected:
	// Message methods
	ObjectPacket createObjectMessage(int packetType) const;
	void broadcastMessage(ObjectPacket& packet);

	virtual void onMessage(int type, DataStream& message) = 0;

public:
	static NetworkID CreateNetworkID();

	NetworkID getNetworkID() const;
	void setHost(NetworkID networkID);
	void setClient(NetworkID networkID);
	bool isHost() const;

	void collectMessages();

	NetworkObjectIdentifier();
};
