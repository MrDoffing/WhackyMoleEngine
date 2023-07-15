#include "pch.h"
#include "NetworkObjectIdentifier.h"
#include "Client.h"

int NetworkObjectIdentifier::s_networkIdentifierCounter = ReservedIdentifier::RI_LENGTH;

int NetworkObjectIdentifier::CreateNetworkID()
{
	return s_networkIdentifierCounter++;
}

ObjectPacket NetworkObjectIdentifier::createObjectMessage(int packetType) const
{
	sf::Packet packet = Client::getInstance()->createLobbyMessage(ClientToServer::LobbyMessage::GeneralBroadcast);
	packet << m_networkID;
	packet << packetType;
	return (ObjectPacket)packet;
}

int NetworkObjectIdentifier::getNetworkID() const
{
	return m_networkID;
}

void NetworkObjectIdentifier::setHost(int networkID)
{
	m_isHost = true;
	m_networkID = networkID;
}

void NetworkObjectIdentifier::setClient(int networkID)
{
	m_isHost = false;
	m_networkID = networkID;
}

void NetworkObjectIdentifier::broadcastMessage(const ObjectPacket& packet)
{
	if (Client::getInstance()->m_gameState != ClientGameState::offline)
		Client::getServerConnection()->send(packet);
}

bool NetworkObjectIdentifier::isHost() const
{
	return m_isHost;
}

void NetworkObjectIdentifier::collectMessages()
{
	if (m_networkID != -1) // if object linked to network
	{
		std::queue<sf::Packet>* messages = Client::getInstance()->getObjectMessageQueue(m_networkID);
		if (messages)
		{
			while (!messages->empty())
			{
				sf::Packet message = messages->front();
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

NetworkObjectIdentifier::NetworkObjectIdentifier(ReservedIdentifier reservedNetworkID)
{
	m_networkID = (int)reservedNetworkID;
}
