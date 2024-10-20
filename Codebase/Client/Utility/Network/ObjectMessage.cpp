#include "pch.h"
#include "ObjectMessage.h"
#include "Client.h"

DataStream ObjectMessage::convertToServerMessage()
{
	// Note: this code is reconstructed from GameServer.cpp and is meant to replicate server behaviour.
	DataStream convertedPacket;
	// Insert server message
	convertedPacket << ServerToClient::Message::GeneralBroadcast;
	// Insert Header info
	convertedPacket.append(m_headerPacket.getDataPtr(), m_headerPacket.getDataSize());
	// Insert message data
	if (!DataStream::empty())
		convertedPacket.append(DataStream::getDataPtr(), DataStream::getDataSize());

	return convertedPacket;
}

DataStream ObjectMessage::convertToClientMessage()
{
	DataStream convertedPacket;
	// Insert pre packet
	convertedPacket.append(m_preServerPacket.getDataPtr(), m_preServerPacket.getDataSize());
	// Insert Header info
	convertedPacket.append(m_headerPacket.getDataPtr(), m_headerPacket.getDataSize());
	// Insert message data
	if (!DataStream::empty())
		convertedPacket.append(DataStream::getDataPtr(), DataStream::getDataSize());

	return convertedPacket;
}

void ObjectMessage::send()
{
	if (Client::getInstance()->getGameConnectionType() != GameConnectionType::Offline) {
		if (m_sendToRemoteServer) { // send to others
			// Note: Valid for both host and client.
			//		 Host will reroute to local server.
			// send to server to broadcast to all other clients
			DataStream packetToHost = convertToClientMessage();
			Client::getInstance()->sendMessageToServer(packetToHost, m_reliable);

		}
		if (m_sendToLocalClient) { // send to self
			// simulate received packet from server.
			// Note packet needs to be converted first before self invoking.
			DataStream packetToClient = convertToServerMessage();
			Client::getInstance()->sendMessageToSelf(packetToClient);
		}
	}
}

ObjectMessage::ObjectMessage(const DataStream& packet, bool reliable, NetworkID networkId_sender, NetworkID networkId_receiver, ClientToServer::NetworkMessageDestination destination, int packetType, bool receiverIsHost, NetworkObjectAllocation::Enum allocationType)
{
	m_preServerPacket = packet;
	m_headerPacket.clear();
	m_headerPacket << allocationType;
	m_headerPacket << networkId_receiver;
	m_headerPacket << networkId_sender;
	m_headerPacket << (uint8_t)destination;
	m_headerPacket << packetType;

	//DataStream::append(packet.getDataPtr(), packet.getDataSize());
	//DataStream::operator<<(networkId_receiver);
	//DataStream::operator<<(networkId_sender);
	//DataStream::operator<<((uint8_t)destination);
	//DataStream::operator<<(packetType);

	m_reliable = reliable;

	// Determine if packet will be sent to local client (reroutes packet to onMessage through Client class)
	// Messages sent to server wont send packet back to sender so need to self invoke call if this is the case.
	m_sendToLocalClient = (destination == ClientToServer::NetworkMessageDestination::All || (receiverIsHost ? destination == ClientToServer::NetworkMessageDestination::Host : destination == ClientToServer::NetworkMessageDestination::Clients));

	// Determine if worth sending packet to server.
	// If packet is only sent to local client, then it is not valuable sending it to the server.
	// Server will always broadcast message to all other connected clients but clients will only read it if destination is for them.
	// This creates an excessive amount of packet sending but the server doesnt know who is the host of the object and can therefore not make the decision on who to sent it to (so it sends it to everyone and lets clients decide).
	m_sendToRemoteServer = !(receiverIsHost && destination == ClientToServer::NetworkMessageDestination::Host); // host sending packet to host will not send its packet to server.
}
