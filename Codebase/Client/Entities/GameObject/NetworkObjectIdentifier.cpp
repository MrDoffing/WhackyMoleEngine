#include "pch.h"
#include "NetworkObjectIdentifier.h"
#include "Client.h"

NetworkID NetworkObjectIdentifier::CreateNetworkID()
{
	return Client::getInstance()->generateNetworkId();
}

ObjectMessage NetworkObjectIdentifier::createInternalMessage(int packetType, ClientToServer::NetworkMessageDestination destination, bool reliable) const
{
	DataStream packet = Client::getInstance()->createMessageToServer(ClientToServer::Message::GeneralBroadcast);
	ObjectMessage msg(packet, reliable, m_networkID, m_networkID, destination, packetType, isHost(), m_allocationType);
	return msg;
}

ObjectMessage NetworkObjectIdentifier::createExternalMessage(int packetType, const NetworkObjectIdentifier& receiverObject, bool reliable) const
{
	DataStream packet = Client::getInstance()->createMessageToServer(ClientToServer::Message::GeneralBroadcast);
	ObjectMessage msg(packet, reliable, m_networkID, receiverObject.getNetworkID(), ClientToServer::NetworkMessageDestination::Host, packetType, receiverObject.isHost(), m_allocationType);
	return msg;
}

NetworkID NetworkObjectIdentifier::getNetworkID() const
{
	return m_networkID;
}

void NetworkObjectIdentifier::setHost(NetworkID networkID)
{
	m_isHost = true;
	m_networkID = networkID;
	m_allocationType = NetworkObjectAllocation::Dynamic;
}

void NetworkObjectIdentifier::setHost(NetworkObjectStaticId::Enum staticNetworkId)
{
	if (staticNetworkId == NetworkObjectStaticId::None)
		return;
	m_isHost = true;
	m_networkID = staticNetworkId;
	m_allocationType = NetworkObjectAllocation::Static;
}

void NetworkObjectIdentifier::setClient(NetworkID networkID)
{
	m_isHost = false;
	m_networkID = networkID;
	m_allocationType = NetworkObjectAllocation::Dynamic;
}

void NetworkObjectIdentifier::setClient(NetworkObjectStaticId::Enum staticNetworkId)
{
	if (staticNetworkId == NetworkObjectStaticId::None)
		return;
	m_isHost = false;
	m_networkID = staticNetworkId;
	m_allocationType = NetworkObjectAllocation::Static;
}

bool NetworkObjectIdentifier::isHost() const
{
	return !isConnected() || m_isHost;
}

bool NetworkObjectIdentifier::isConnected() const
{
	return m_networkID != NETWORK_ID_NULL;
}

void NetworkObjectIdentifier::collectMessages()
{
	if (isConnected()) // if object linked to network
	{
		std::queue<DataStream>* messages = Client::getInstance()->getObjectMessageQueue(m_networkID, m_allocationType);
		if (messages)
		{
			while (!messages->empty())
			{
				DataStream& message = messages->front();
				// read sender
				NetworkID networkId_sender;
				message >> networkId_sender;
				bool isInternalMessage = (networkId_sender == getNetworkID());
				// read destination
				uint8_t uint8_destination;
				message >> uint8_destination;
				ClientToServer::NetworkMessageDestination destination = (ClientToServer::NetworkMessageDestination)uint8_destination;
				bool isCorrectDestination = (destination == ClientToServer::NetworkMessageDestination::All || (isHost() ? destination == ClientToServer::NetworkMessageDestination::Host : destination == ClientToServer::NetworkMessageDestination::Clients));
				if (isCorrectDestination) {
					// read message type
					int type;
					message >> type;
					// forward message
					if (type == -1) {
						// forward as bound function
						int bindingId;
						message >> bindingId;
						m_messageBindings.forwardMessage(bindingId, message);
					}
					else {
						// forward as default event
						try
						{
							if (isInternalMessage)
								onInternalMessage(type, message);
							else
								onExternalMessage(type, networkId_sender, message);
						}
						catch (const std::exception& e)
						{
							std::string logMsg = std::string("Caught exception: ") + std::string(e.what());
							LOG_ERROR(logMsg.c_str());
						}
					}
				}
				messages->pop();
			}
		}
	}
}

NetworkObjectIdentifier::NetworkObjectIdentifier()
{
}

NetworkObjectIdentifier::~NetworkObjectIdentifier()
{
	if (isHost() && isConnected() && m_allocationType == NetworkObjectAllocation::Dynamic)
		Client::getInstance()->freeNetworkId(m_networkID);
}
