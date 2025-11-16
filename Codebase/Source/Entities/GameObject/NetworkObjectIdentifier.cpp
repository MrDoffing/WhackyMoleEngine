#include "pch.h"
#include "NetworkObjectIdentifier.h"
#include "Network.h"

NetworkID NetworkObjectIdentifier::CreateNetworkID()
{
	return Network::getInstance()->generateNetworkId();
}

ObjectMessage NetworkObjectIdentifier::createInternalMessage(int packetType, NetworkMessageDestination destination, bool reliable) const
{
	DataStream packet = Network::getInstance()->createMessageToServer(ClientToServer::Message::GeneralBroadcast);
	ObjectMessage msg(packet, reliable, m_networkID, m_networkID, destination, packetType, isHost(), m_allocationType);
	return msg;
}

ObjectMessage NetworkObjectIdentifier::createExternalMessage(int packetType, const NetworkObjectIdentifier& receiverObject, bool reliable) const
{
	DataStream packet = Network::getInstance()->createMessageToServer(ClientToServer::Message::GeneralBroadcast);
	ObjectMessage msg(packet, reliable, m_networkID, receiverObject.getNetworkID(), NetworkMessageDestination::Host, packetType, receiverObject.isHost(), m_allocationType);
	return msg;
}

NetworkID NetworkObjectIdentifier::getNetworkID() const
{
	return m_networkID;
}

void NetworkObjectIdentifier::setHost(NetworkID networkID, ClientID ownerId)
{
	m_isHost = true;
	m_networkID = networkID;
	m_allocationType = NetworkObjectAllocation::Dynamic;
	m_clientId_owner = ownerId;
}

void NetworkObjectIdentifier::setHost(NetworkObjectStaticId::Enum staticNetworkId)
{
	if (staticNetworkId == NetworkObjectStaticId::None)
		return;
	m_isHost = true;
	m_networkID = staticNetworkId;
	m_allocationType = NetworkObjectAllocation::Static;
}

void NetworkObjectIdentifier::setClient(NetworkID networkID, ClientID ownerId)
{
	m_isHost = false;
	m_networkID = networkID;
	m_allocationType = NetworkObjectAllocation::Dynamic;
	m_clientId_owner = ownerId;
}

void NetworkObjectIdentifier::setClient(NetworkObjectStaticId::Enum staticNetworkId)
{
	if (staticNetworkId == NetworkObjectStaticId::None)
		return;
	m_isHost = false;
	m_networkID = staticNetworkId;
	m_allocationType = NetworkObjectAllocation::Static;
}

ClientID NetworkObjectIdentifier::getOwner() const
{
	return m_clientId_owner;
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
		std::queue<DataStream>* messages = Network::getInstance()->getObjectMessageQueue(m_networkID, m_allocationType);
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
				NetworkMessageDestination destination = (NetworkMessageDestination)uint8_destination;
				bool isCorrectDestination = (destination == NetworkMessageDestination::All || destination == NetworkMessageDestination::Others || (isHost() ? destination == NetworkMessageDestination::Host : destination == NetworkMessageDestination::Clients));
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
							ErrorLogger::logError(logMsg.c_str());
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
		Network::getInstance()->freeNetworkId(m_networkID);
}
