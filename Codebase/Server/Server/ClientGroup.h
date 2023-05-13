#pragma once
#include "NetworkUtility.h"

class ClientGroup
{
private:
	GroupId m_id = -1;
	NetShared::GroupStatus m_status = NetShared::GroupStatus::Idling;
	std::vector<std::shared_ptr<GameClientConnection>> m_clients; // list of clients in group (includes host)
	std::shared_ptr<GameClientConnection> m_host;
private:
	void removeClient(size_t index);

public:
	GroupId getId() const;
	bool isEmpty() const;
	NetShared::GroupInfo getInfo() const;
	const std::shared_ptr<GameClientConnection>& getHost() const;
	const std::vector<std::shared_ptr<GameClientConnection>>& getClients() const;

	// Add client to group. Returns false if already in group.
	bool addClient(std::shared_ptr<GameClientConnection> client);
	// Remove client from group. Returns false if not in group. Might make new host.
	bool removeClient(std::shared_ptr<GameClientConnection> client);
	bool findClient(std::shared_ptr<GameClientConnection> client, int& index) const;

	void notifyMembersOfInfo();
	void kickAllMembers();

	ClientGroup(GroupId id, std::shared_ptr<GameClientConnection> host);
};