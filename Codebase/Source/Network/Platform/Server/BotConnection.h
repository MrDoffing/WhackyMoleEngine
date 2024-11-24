#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"
#include "I_Connection.h"

class BotConnection : public I_Connection
{
private:
	ClientID m_clientId;
	CSteamID m_steamId;
	const HSteamNetConnection m_hConn = k_HSteamNetConnection_Invalid;
	bool m_connected = false;

private:
	void _send(const DataStream& packet, bool reliable = true) override;

public:
	ClientID getClientId() const override { return m_clientId; }
	CSteamID getSteamId() const override { return m_steamId; }
	HSteamNetConnection getConnectionHandle() const override { return m_hConn; }

	bool isConnected() override { return m_connected; }

	bool receive(int& id, DataStream& packet) override;

	void disconnect() override;

	BotConnection(CSteamID id);
};