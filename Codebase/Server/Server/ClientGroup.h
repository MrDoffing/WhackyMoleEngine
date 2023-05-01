#pragma once
#include "NetworkUtility.h"

typedef int GroupId;

class ClientGroup
{
private:
	GroupId m_id = -1;
	std::vector<std::shared_ptr<GameClientConnection>> m_clients; // list of clients in group (includes host)
	std::shared_ptr<GameClientConnection> m_host;
private:
	bool findClient(std::shared_ptr<GameClientConnection> client, int& index) const;

public:
	GroupId getId() const;
	const std::shared_ptr<GameClientConnection>& getHost() const;
	const std::vector<std::shared_ptr<GameClientConnection>>& getClients() const;

	void addClient(std::shared_ptr<GameClientConnection> client);
	void removeClient(std::shared_ptr<GameClientConnection> client);

	ClientGroup(GroupId id, std::shared_ptr<GameClientConnection> host);
};