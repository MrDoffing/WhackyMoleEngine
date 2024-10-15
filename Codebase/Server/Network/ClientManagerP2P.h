#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"
#include "I_ClientManager.h"

class ClientManagerP2P : public I_ClientManager
{
private:
	ClientID m_clientId = CLIENT_ID_NULL;
	CSteamID m_steamId = k_steamIDNil;
	bool m_isConnected = false;

	HSteamNetConnection m_hServerConnection = k_HSteamNetConnection_Invalid;

	std::unique_ptr<std::thread> m_connectThread;

private:
	virtual void onConnect() override = 0;
	virtual void onConnectAttemptFailure() override = 0;
	virtual void onDisconnect() override = 0;
	virtual void onMessage(int id, DataStream packet) override = 0;

	void _send(const DataStream& packet, bool reliable = true) override;

	virtual std::string prettyPrintBytes(float bytes);

	// client connection state
	// All connection changes are handled through this callback
	STEAM_CALLBACK(ClientManagerP2P, onNetConnectionStatusChanged, SteamNetConnectionStatusChangedCallback_t);

public:
	/*
	* Returns clientId given by server.
	* Might return -1 if server's client id package hasnt arrived yet. (Refactor code if this becomes a problem)
	*/
	ClientID getClientId() const override;
	CSteamID getSteamId() const override;
	bool isConnected() const override;

	// Asynchrounous Call. Will call onConnect on success or onConnectAttemptFailure if failed.
	void connect(CSteamID steamId) override;
	void disconnect() override;

	void update(double dt) override;

	void imguiNetworkStats() override;

	/*
	* Simulates receiving message from server.
	* Use when message is designated to local client.
	 */
	void onMessage_selfInvoke(DataStream packet) override;

	ClientManagerP2P();
	~ClientManagerP2P();
};