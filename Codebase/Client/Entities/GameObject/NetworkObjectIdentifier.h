#pragma once

typedef sf::Packet ObjectPacket;

class NetworkObjectIdentifier {
public:
	enum ReservedIdentifier {
		RI_Scene,
		RI_LENGTH
	};
	enum NetworkClass {
		NOT_Worm
	};
private:
	static int s_networkIdentifierCounter;

	int m_networkID = -1;
	bool m_isHost = false;

protected:
	// Message methods
	ObjectPacket createObjectMessage(int packetType) const;
	void broadcastMessage(const ObjectPacket& packet);

	virtual void onMessage(int type, sf::Packet& message) = 0;

public:
	static int CreateNetworkID();

	int getNetworkID() const;
	void setHost(int networkID);
	void setClient(int networkID);
	bool isHost() const;

	void collectMessages();

	NetworkObjectIdentifier();
	// Create network object identifier from reserved identifier
	NetworkObjectIdentifier(ReservedIdentifier reservedNetworkID);
};
