#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"

class ServerConnection
{
private:
	ClientId m_clientId = 0;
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
	ClientId getClientId() const;
	bool isConnected() const;

	// Asynchrounous Call. Will call onConnect on success or onConnectAttemptFailure if failed.
	void connect(sf::IpAddress ipAddress, unsigned short port, sf::Time timeout = sf::Time::Zero);
	void disconnect();

	void update(double dt);

	DataStream createMessage(int id);
	void send(DataStream& packet, ProtocolMode mode = ProtocolMode::TCP);
	void send(int id, ProtocolMode mode = ProtocolMode::TCP);
	template<typename STRUCT>
	void send(int id, const STRUCT& data, ProtocolMode mode = ProtocolMode::TCP);

	void imguiNetworkStats();

	ServerConnection();
	~ServerConnection();
};

template<typename STRUCT>
inline void ServerConnection::send(int id, const STRUCT& data, ProtocolMode mode)
{
	DataStream packet = createMessage(id);
	packet.append((char*)&data, sizeof(STRUCT));
	send(packet, mode);
}