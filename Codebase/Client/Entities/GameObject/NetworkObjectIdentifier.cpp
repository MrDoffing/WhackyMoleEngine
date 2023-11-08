#include "pch.h"
#include "NetworkObjectIdentifier.h"
#include "Client.h"

UINT64 NetworkObjectIdentifier::CreateNetworkID()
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

UINT64 NetworkObjectIdentifier::getNetworkID() const
{
	return m_networkID;
}

void NetworkObjectIdentifier::setHost(UINT64 networkID)
{
	m_isHost = true;
	m_networkID = networkID;
}

void NetworkObjectIdentifier::setClient(UINT64 networkID)
{
	m_isHost = false;
	m_networkID = networkID;
}

void NetworkObjectIdentifier::broadcastMessage(ObjectPacket& packet)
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
