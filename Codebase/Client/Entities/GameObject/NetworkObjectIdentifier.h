#pragma once
#include "DataStream.h"
#include "NetworkIdSystemDefines.h"

typedef DataStream ObjectPacket;

class NetworkObjectIdentifier {
public:
	enum NetworkClass {
		NOT_Worm,
		NOT_Shard
	};
private:

	NetworkID m_networkID = NETWORK_ID_NULL;
	bool m_isHost = false;

protected:
	// Message methods
	ObjectPacket createObjectMessage(int packetType) const;
	void broadcastMessage(ObjectPacket& packet, bool reliable = true);

	virtual void onMessage(int type, DataStream& message) = 0;

public:
	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Returns unique network identifier.
	*/
	static NetworkID CreateNetworkID();

	/* Returns objects network id */
	NetworkID getNetworkID() const;
	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Sets object as host.
	*/
	void setHost(NetworkID networkID);
	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Sets object as client.
	*/
	void setClient(NetworkID networkID);
	/*
	* Returns true if host.
	* Host: local object. (local player is responsible for simulation of object)
	* Client: remote object. (object is synced with remote object)
	*/
	bool isHost() const;

	/* 
	* Fetches availables messages and calls onMessage method.
	* Use in update method of gameobject to fetch messages sent from remote object.
	*/
	void collectMessages();

	NetworkObjectIdentifier();
	virtual ~NetworkObjectIdentifier();
};
