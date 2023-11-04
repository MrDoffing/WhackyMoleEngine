#pragma once
#include "DataStream.h"

typedef DataStream ObjectPacket;

class NetworkObjectIdentifier {
public:
	enum NetworkClass {
		NOT_Worm
	};
private:

	UINT64 m_networkID = 0;
	bool m_isHost = false;

protected:
	// Message methods
	ObjectPacket createObjectMessage(int packetType) const;
	void broadcastMessage(ObjectPacket& packet);

	virtual void onMessage(int type, DataStream& message) = 0;

public:
	static UINT64 CreateNetworkID();

	UINT64 getNetworkID() const;
	void setHost(UINT64 networkID);
	void setClient(UINT64 networkID);
	bool isHost() const;

	void collectMessages();

	NetworkObjectIdentifier();
};
