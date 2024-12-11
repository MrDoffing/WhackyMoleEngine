#pragma once
#include "I_ServerConnection.h"
#include "isteamnetworkingsockets.h"

class Host_ServerConnection : public I_ServerConnection
{
private:
	ClientID m_clientId = CLIENT_ID_NULL;
	CSteamID m_steamId = k_steamIDNil;
	bool m_isConnected = true;

private:
	void _send(const DataStream& packet, bool reliable = true) override;

public:
	ClientID getClientId() const override { return m_clientId; }
	CSteamID getSteamId() const override { return m_steamId; }
	bool isConnected() const override { return m_isConnected; }
	bool isConnecting() const override { return false; }

	void connect(CSteamID steamId) override;
	void disconnect() override;

	void update(double dt) override;

	/*
	* Simulates receiving message from server.
	* Use when message is designated to local client.
	 */
	void onMessage_selfInvoke(DataStream packet) override;

	void imguiNetworkStats() override {
		ImGui::Text("Host Connection!");
	}

	Host_ServerConnection(I_ServerConnectionCallback& callback) :
		I_ServerConnection(callback) {}

};