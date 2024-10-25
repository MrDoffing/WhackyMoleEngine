#pragma once
#include "DataStream.h"
#include "NetworkUtility.h"
#include "ObjectMessage.h"

class NetworkObjectIdentifier {
private:

	NetworkObjectAllocation::Enum m_allocationType = (NetworkObjectAllocation::Enum)0;
	NetworkID m_networkID = NETWORK_ID_NULL;
	bool m_isHost = false;

protected:
	/* Sends internal object message to destination. */
public:
	ObjectMessage createInternalMessage(int packetType, ClientToServer::NetworkMessageDestination destination, bool reliable = true) const;
protected:
	/* Sends external object message to host. Used to send messages to other networked objects. Target networked object will receive it through onExternalMessage(). */
	ObjectMessage createExternalMessage(int packetType, const NetworkObjectIdentifier& receiverObject, bool reliable = true) const;

	/* Called when a message from internal host/client object is received */
	virtual void onInternalMessage(int type, DataStream& message) = 0;
	/* Called when a message from external network object is received */
	virtual void onExternalMessage(int type, NetworkID networkId_sender, DataStream& message) {};

	/*
	* Fetches availables messages and calls onMessage/onRemoteMessage method.
	* Use in update method of gameobject to fetch messages sent from host/client objects.
	*/
	void collectMessages();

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
	void setHost(NetworkObjectStaticId::Enum staticNetworkId);

	/*
	* NOT TO BE USED IN GAMEOBJECT!
	* Sets object as client.
	*/
	void setClient(NetworkID networkID);
	void setClient(NetworkObjectStaticId::Enum staticNetworkId);

	/*
	* Returns true if host.
	* Host: local object. (local player is responsible for simulation of object)
	* Client: remote object. (object is synced with remote object)
	*/
	bool isHost() const;

	NetworkObjectIdentifier();
	virtual ~NetworkObjectIdentifier();
};
