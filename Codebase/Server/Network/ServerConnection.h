#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"

class ServerConnection
{
private:
	ClientID m_clientId = CLIENT_ID_NULL;
	CSteamID m_steamId;
	bool m_isConnected = false;

	HSteamNetConnection m_hServerConnection = k_HSteamNetConnection_Invalid;

	std::unique_ptr<std::thread> m_connectThread;

private:
	virtual void onConnect() = 0;
	virtual void onConnectAttemptFailure() = 0;
	virtual void onDisconnect() = 0;
	virtual void onMessage(int id, DataStream packet) = 0;

	virtual std::string prettyPrintBytes(float bytes);

	// client connection state
	// All connection changes are handled through this callback
	STEAM_CALLBACK(ServerConnection, onNetConnectionStatusChanged, SteamNetConnectionStatusChangedCallback_t);

public:
	/*
	* Returns clientId given by server.
	* Might return -1 if server's client id package hasnt arrived yet. (Refactor code if this becomes a problem)
	*/
	ClientID getClientId() const;
	bool isConnected() const;

	// Asynchrounous Call. Will call onConnect on success or onConnectAttemptFailure if failed.
	void connect(uint32 ipAddress, unsigned short port, sf::Time timeout = sf::Time::Zero);
	void disconnect();

	void update(double dt);

	DataStream createMessage(int id);
	void send(DataStream& packet, bool reliable = true);
	void send(int id, bool reliable = true);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, bool reliable = true);

	/*
	* Simulates receiving message from server.
	* Use when message is designated to local client.
	 */
	void onMessage_selfInvoke(DataStream packet);

	void imguiNetworkStats();

	ServerConnection();
	~ServerConnection();
};

template<typename STRUCT>
inline void ServerConnection::send(int id, const STRUCT& data, bool reliable)
{
	DataStream packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, reliable);
}