#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"
#include "I_Connection.h"

class ClientConnection : public I_Connection
{
private:
	ClientID m_clientId;
	CSteamID m_steamId;
	HSteamNetConnection m_hConn;
	bool m_connected = false;

private:
	void _send(const DataStream& packet, bool reliable = true) override;

public:
	ClientID getClientId() const override;
	CSteamID getSteamId() const override;
	HSteamNetConnection getConnectionHandle() const override;

	bool isConnected() override;

	bool receive(int& id, DataStream& packet) override;

	void disconnect() override;

	ClientConnection(CSteamID id, HSteamNetConnection hConn);
};