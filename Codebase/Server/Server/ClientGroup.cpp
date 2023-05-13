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

void ClientGroup::notifyMembersOfInfo()
{
	NetShared::GroupInfo info = getInfo();
	for (size_t iMember = 0; iMember < m_clients.size(); iMember++)
	{
		sf::Packet packet;
		bool isGroupHost = (m_clients[iMember] == getHost());
		packet << ServerToClient::packageType::UpdateGroup;
		packet << isGroupHost;
		packet << info;
		m_clients[iMember]->sendPacket(packet);
	}
}

void ClientGroup::kickAllMembers()
{
	for (size_t i = 0; i < m_clients.size(); i++)
	{
		sf::Packet packet;
		packet << ServerToClient::packageType::LeaveGroup;
		packet << (uint8_t)NetShared::LeaveGroupCause::ServerKicked;
		m_clients[i]->sendPacket(packet);
		removeClient(i);
	}
}

void ClientGroup::removeClient(size_t index)
{
	std::shared_ptr<GameClientConnection> client = m_clients[index];
	bool isHostLeaving = (m_host == client);
	client->setGroup(-1);
	m_clients.erase(m_clients.begin() + index);
	if (isHostLeaving) {
		m_host.reset();
		if (!m_clients.empty()) {
			// get new host
			m_host = m_clients.front(); // oldest member becomes host
		}
	}
}

GroupId ClientGroup::getId() const
{
	return m_id;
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
		info.members[i].clientId = m_clients[i]->getId();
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

bool ClientGroup::addClient(std::shared_ptr<GameClientConnection> client)
{
	int idx;
	if (!findClient(client, idx)) {
		client->setGroup(m_id);
		m_clients.push_back(client); // add if not in group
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

ClientGroup::ClientGroup(GroupId id, std::shared_ptr<GameClientConnection> host) :
	m_id(id),
	m_host(host)
{
	addClient(host);
}
