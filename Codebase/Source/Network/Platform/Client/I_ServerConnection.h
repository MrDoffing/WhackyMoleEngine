#pragma once
#include "I_PacketSender.h"
#include "I_ServerConnectionCallback.h"
#include "ClientID.h"
#include "isteamuser.h"

class I_ServerConnection : public I_ServerConnectionCallback, public I_PacketSender
{
public:
	I_ServerConnectionCallback& m_callback;
protected:
	void onConnect() override { m_callback.onConnect(); };
	void onConnectAttemptFailure() override { m_callback.onConnectAttemptFailure(); };
	void onDisconnect() override { m_callback.onDisconnect(); };
	void onMessage(int id, DataStream packet) override { m_callback.onMessage(id, std::move(packet)); };

	/*
	* I_PacketSender Interface
	*/
	virtual void _send(const DataStream& packet, bool reliable = true) override = 0;

public:
	/*
	* Abstract Interface
	*/
	virtual ClientID getClientId() const = 0;
	virtual CSteamID getSteamId() const = 0;
	virtual bool isConnected() const = 0;
	virtual bool isConnecting() const = 0;

	virtual void connect(CSteamID steamId) = 0;
	virtual void disconnect() = 0;

	virtual void update(double dt) = 0;

	/*
	* Simulates receiving message from server.
	* Use when message is designated to local client.
	 */
	virtual void onMessage_selfInvoke(DataStream packet) = 0;

	virtual void imguiNetworkStats() = 0;

	I_ServerConnection(I_ServerConnectionCallback& callback) :
		m_callback(callback) {}
	virtual ~I_ServerConnection() = default;
};
