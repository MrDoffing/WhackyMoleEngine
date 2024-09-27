#pragma once
#include "DataStream.h"
#include "NetworkUtility.h"

class ObjectMessage : public DataStream {
private:
	DataStream m_preServerPacket;
	DataStream m_headerPacket;

	bool m_sendToLocalClient;
	bool m_sendToRemoteServer;
	bool m_reliable;
public:
	DataStream convertToServerMessage();
	DataStream convertToClientMessage();
	void send();
	ObjectMessage(const DataStream& packet, bool reliable, NetworkID networkId_sender, NetworkID networkId_receiver, ClientToServer::NetworkMessageDestination destination, int packetType, bool receiverIsHost, NetworkObjectAllocation::Enum allocationType);
};