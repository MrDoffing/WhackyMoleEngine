#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"
#include "I_ClientManager.h"

class ClientManagerLocal : public I_ClientManager
{
private:
	ClientID m_clientId = CLIENT_ID_NULL;
	CSteamID m_steamId = k_steamIDNil;
	bool m_isConnected = true;

private:
	virtual void onConnect() override = 0;
	virtual void onConnectAttemptFailure() override = 0;
	virtual void onDisconnect() override = 0;
	virtual void onMessage(int id, DataStream packet) override = 0;

	void _send(const DataStream& packet, bool reliable = true) override;

public:
	ClientID getClientId() const override { return m_clientId; }
	CSteamID getSteamId() const override { return m_steamId; }
	bool isConnected() const override { return m_isConnected; }

	void connect(CSteamID steamId) override;
	void disconnect() override;

	void update(double dt) override;

	/*
	* Simulates receiving message from server.
	* Use when message is designated to local client.
	 */
	void onMessage_selfInvoke(DataStream packet) override;

	void imguiNetworkStats() override {}

};