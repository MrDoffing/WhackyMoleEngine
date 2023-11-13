#include "pch.h"
#include "NetworkObjectIdentifier.h"
#include "Client.h"

NetworkID NetworkObjectIdentifier::CreateNetworkID()
{
	return Client::getInstance()->generateNetworkId();
}

ObjectPacket NetworkObjectIdentifier::createObjectMessage(int packetType) const
{
	DataStream packet = Client::getInstance()->createLobbyMessage(ClientToServer::LobbyMessage::GeneralBroadcast);
	packet << m_networkID;
	packet << packetType;
	return (ObjectPacket)packet;
}

NetworkID NetworkObjectIdentifier::getNetworkID() const
{
	return m_networkID;
}

void NetworkObjectIdentifier::setHost(NetworkID networkID)
{
	m_isHost = true;
	m_networkID = networkID;
}

void NetworkObjectIdentifier::setClient(NetworkID networkID)
{
	m_isHost = false;
	m_networkID = networkID;
}

void NetworkObjectIdentifier::broadcastMessage(ObjectPacket& packet, bool reliable)
{
	if (Client::getInstance()->m_gameState != ClientGameState::offline)
		Client::getServerConnection()->send(packet, reliable);
}

bool NetworkObjectIdentifier::isHost() const
{
	return m_isHost;
}

void NetworkObjectIdentifier::collectMessages()
{
	if (m_networkID != 0) // if object linked to network
	{
		std::queue<DataStream>* messages = Client::getInstance()->getObjectMessageQueue(m_networkID);
		if (messages)
		{
			while (!messages->empty())
			{
				DataStream message = messages->front();
				messages->pop();
				int type;
				message >> type;
				onMessage(type, message);
			}
		}
	}
}

NetworkObjectIdentifier::NetworkObjectIdentifier()
{
}

NetworkObjectIdentifier::~NetworkObjectIdentifier()
{
	if (isHost() && m_networkID != NETWORK_ID_NULL)
		Client::getInstance()->freeNetworkId(m_networkID);
}
