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

GroupId ClientGroup::getId() const
{
	return m_id;
}

const std::shared_ptr<GameClientConnection>& ClientGroup::getHost() const
{
	return m_host;
}

const std::vector<std::shared_ptr<GameClientConnection>>& ClientGroup::getClients() const
{
	return m_clients;
}

void ClientGroup::addClient(std::shared_ptr<GameClientConnection> client)
{
	int idx;
	if (!findClient(client, idx))
		m_clients.push_back(client); // add if not in group
}

void ClientGroup::removeClient(std::shared_ptr<GameClientConnection> client)
{
	int idx;
	if (findClient(client, idx)) {
		m_clients.erase(m_clients.begin() + idx);
	}
}

ClientGroup::ClientGroup(GroupId id, std::shared_ptr<GameClientConnection> host) :
	m_id(id),
	m_host(host)
{
	addClient(host);
}
