#pragma once
#include "NetworkUtility.h"
#include "GameClientConnection.h"

class ClientGroup
{
private:
	GroupId m_id = -1;
	NetShared::GroupStatus m_status = NetShared::GroupStatus::Idling;
	std::vector<std::shared_ptr<GameClientConnection>> m_clients; // list of clients in group (includes host)
	std::shared_ptr<GameClientConnection> m_host;
	int m_connectedLobbyId = -1;
private:
	void removeClient(size_t index);

	// Add client to group. Returns false if already in group.
	bool addClient(std::shared_ptr<GameClientConnection> client);
	// Remove client from group. Returns false if not in group. Might make new host.
	bool removeClient(std::shared_ptr<GameClientConnection> client);
public:
	GroupId getId() const;
	void setStatus(NetShared::GroupStatus status);
	bool isEmpty() const;
	NetShared::GroupInfo getInfo() const;
	const std::shared_ptr<GameClientConnection>& getHost() const;
	const std::vector<std::shared_ptr<GameClientConnection>>& getClients() const;

	void setConnectedLobbyId(int lobbyId);
	int getConnectedLobbyId() const;

	bool findClient(std::shared_ptr<GameClientConnection> client, int& index) const;

	void sendPacket(const sf::Packet& packet);
	void notifyMembersOfInfo();
	void disconnectAllMembers(NetShared::LeaveGroupCause cause);

	bool connect(std::shared_ptr<GameClientConnection> client);
	bool disconnect(std::shared_ptr<GameClientConnection> client, NetShared::LeaveGroupCause cause);

	ClientGroup(GroupId id);
};