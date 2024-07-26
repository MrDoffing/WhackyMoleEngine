#include "pch.h"
#include "ClientGroup.h"

bool ClientGroup::findClient(std::shared_ptr<GameClientConnection> client, int& index) const
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		if (m_clients[i].get() == client.get()) {
			index = (int)i;
			return true;
		}
	}
	// did not find client
	index = -1;
	return false;
}

void ClientGroup::sendPacket(const DataStream& packet)
{
	for (size_t i = 0; i < m_clients.size(); i++) {
		DataStream packetCopy = packet;
		m_clients[i]->getConnection()->send(packetCopy);
	}
}

void ClientGroup::notifyMembersOfInfo()
{
	NetShared::GroupInfo info = getInfo();
	for (size_t iMember = 0; iMember < m_clients.size(); iMember++)
	{
		DataStream packet;
		bool isGroupHost = (m_clients[iMember] == getHost());
		packet << ServerToClient::packageType::UpdateGroup;
		packet << isGroupHost;
		packet << info;
		m_clients[iMember]->getConnection()->send(packet);
	}
}

void ClientGroup::disconnectAllMembers(NetShared::LeaveGroupCause cause)
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		DataStream packet;
		packet << ServerToClient::packageType::LeaveGroup;
		packet << (uint8_t)cause;
		m_clients[i]->getConnection()->send(packet);
		removeClient(i);
	}
}

bool ClientGroup::connect(std::shared_ptr<GameClientConnection> client)
{
	if (client == nullptr)
		return false;
	if (client->getConnectedGroupId() != GROUP_ID_NULL) {
		std::cout << "Warning: Client " << client->getClientId() << " is already in group " << client->getConnectedGroupId() << std::endl;
		return false;
	}

	if (client != nullptr) {
		// add to list
		if (addClient(client)) {
			// send group info to members
			notifyMembersOfInfo();

			std::cout << "Connecting client " << client->getClientId() << " to group " << getId() << std::endl;
			return true;
		}
	}
	std::cout << "Warning: Failed connecting client " << client->getClientId() << " to group " << getId() << std::endl;
	return false;
}

bool ClientGroup::disconnect(std::shared_ptr<GameClientConnection> client, NetShared::LeaveGroupCause cause)
{
	if (client == nullptr)
		return false;
	if (client->getConnectedGroupId() == GROUP_ID_NULL) {
		std::cout << "Warning: Client " << client->getClientId() << " is not in a group!" << std::endl;
		return false;
	}

	if (removeClient(client)) {
		// notify members
		notifyMembersOfInfo();

		// force member to leave
		DataStream packet = client->getConnection()->createMessage(ServerToClient::packageType::LeaveGroup);
		packet << (uint8_t)cause;
		client->getConnection()->send(packet);

		std::cout << "Disconnected client " << client->getClientId() << " from group " << getId() << std::endl;

		return true;
	}
	std::cout << "Warning: Failed disconnecting client " << client->getClientId() << " from group " << getId() << std::endl;
	return false; // failed removing client
}

void ClientGroup::removeClient(size_t index)
{
	std::shared_ptr<GameClientConnection> client = m_clients[index];
	bool isHostLeaving = (m_host == client);
	client->setConnectedGroupId(GROUP_ID_NULL);
	m_clients.erase(m_clients.begin() + index);
	if (isHostLeaving) {
		m_host.reset();
		if (!m_clients.empty()) {
			// get new host
			m_host = m_clients.front(); // oldest member becomes host
		}
	}
}

GroupID ClientGroup::getId() const
{
	return m_id;
}

void ClientGroup::setStatus(NetShared::GroupStatus status)
{
	m_status = status;
	// send group info to members
	notifyMembersOfInfo();
}

bool ClientGroup::isEmpty() const
{
	return m_clients.size() == 0;
}

NetShared::GroupInfo ClientGroup::getInfo() const
{
	NetShared::GroupInfo info;
	info.id = getId();
	info.status = m_status;
	info.nrOfMembers = m_clients.size();
	int groupSize = min((int)m_clients.size(), ARRAYSIZE(info.members));
	for (size_t i = 0; i < groupSize; i++) {
		info.members[i].clientId = m_clients[i]->getClientId();
		info.members[i].name = m_clients[i]->getWideName();
	}
	return info;
}

const std::shared_ptr<GameClientConnection>& ClientGroup::getHost() const
{
	return m_host;
}

const std::vector<std::shared_ptr<GameClientConnection>>& ClientGroup::getClients() const
{
	return m_clients;
}

void ClientGroup::setConnectedLobbyId(LobbyID lobbyId)
{
	m_connectedLobbyId = lobbyId;
}

LobbyID ClientGroup::getConnectedLobbyId() const
{
	return m_connectedLobbyId;
}

bool ClientGroup::addClient(std::shared_ptr<GameClientConnection> client)
{
	int idx;
	if (!findClient(client, idx)) {
		client->setConnectedGroupId(m_id);
		m_clients.push_back(client); // add if not in group
		// set as host if no host exists
		if (m_host == nullptr)
			m_host = client;
		return true;
	}
	return false;
}

bool ClientGroup::removeClient(std::shared_ptr<GameClientConnection> client)
{
	int idx;
	if (findClient(client, idx)) {
		removeClient((size_t)idx);
		return true;
	}
	return false;
}

ClientGroup::ClientGroup(GroupID id) :
	m_id(id)
{

}
