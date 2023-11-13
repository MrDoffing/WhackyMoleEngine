#include "pch.h"
#include "ObjectMessage.h"
#include "Client.h"

DataStream ObjectMessage::convertToServerMessage(DataStream& packet)
{
	// Note: this code is reconstructed from Server.cpp and Lobby.cpp and is meant to replicate server behaviour.
	// assert packet
	int serverMessage;
	packet >> serverMessage;
	assert(serverMessage == (int)ClientToServer::ServerMessage::MessageToLobby); // must be message to lobby
	LobbyID lobbyId;
	packet >> lobbyId; // dont care what lobbyId it is
	int lobbyMessage;
	packet >> lobbyMessage;
	assert(lobbyMessage == (int)ClientToServer::LobbyMessage::GeneralBroadcast); // must be specific lobby message

	const char* dataPtr = (const char*)packet.getDataPtr();
	dataPtr += packet.getReadCount(); // offset to remaining data
	size_t remainingPacketSize = packet.getDataSize() - packet.getReadCount();

	// recreate server packet
	DataStream serverToClientPacket;
	serverToClientPacket << ServerToClient::packageType::GeneralBroadcast;
	serverToClientPacket.append(dataPtr, remainingPacketSize);

	return serverToClientPacket;
}

void ObjectMessage::send()
{
	if (Client::getInstance()->m_gameState != ClientGameState::offline) {
		if (m_sendToRemoteServer) {
			Client::getServerConnection()->send(*this, m_reliable);
		}
		if (m_sendToLocalClient) {
			// simulate received packet from server.
			// Note packet needs to be converted first before self invoking.
			Client::getServerConnection()->onMessage_selfInvoke(convertToServerMessage(*this));
		}
	}
}

ObjectMessage::ObjectMessage(const DataStream& packet, bool reliable, NetworkID networkId_sender, NetworkID networkId_receiver, ClientToServer::NetworkMessageDestination destination, int packetType, bool receiverIsHost)
{
	DataStream::append(packet.getDataPtr(), packet.getDataSize());
	DataStream::operator<<(networkId_receiver);
	DataStream::operator<<(networkId_sender);
	DataStream::operator<<((uint8_t)destination);
	DataStream::operator<<(packetType);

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
