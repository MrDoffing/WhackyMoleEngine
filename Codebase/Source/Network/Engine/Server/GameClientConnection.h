#pragma once
#include "NetworkUtility.h"
#include "I_Connection.h"

class GameClientConnection
{
private:
	std::shared_ptr<I_Connection> m_connection;

	std::string m_name;

	NetworkRangeID m_networkRangeId = NETWORK_RANGE_ID_NULL;

	bool m_loadedGame = false;

private:

public:
	std::shared_ptr<I_Connection>& getConnection();
	ClientID getClientId() const;
	void setName(std::string name);
	std::string getName() const;
	std::wstring getWideName() const;

	void setNetworkRangeId(NetworkRangeID networkRangeId);
	NetworkRangeID getNetworkRangeId() const;

	void setLoadedGame(bool state);
	bool hasLoadedGame() const;

	GameClientConnection(std::shared_ptr<I_Connection> connection);
	~GameClientConnection();
};
