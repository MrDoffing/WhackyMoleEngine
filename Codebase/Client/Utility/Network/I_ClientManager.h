#pragma once
#include "I_PacketSender.h"
#include "NetworkUtility.h"

class I_ClientManager : public I_PacketSender
{
private:
	virtual void onConnect() = 0;
	virtual void onConnectAttemptFailure() = 0;
	virtual void onDisconnect() = 0;
	virtual void onMessage(int id, DataStream packet) = 0;

	virtual void _send(const DataStream& packet, bool reliable = true) override = 0;

public:
	virtual ClientID getClientId() const = 0;
	virtual CSteamID getSteamId() const = 0;
	virtual bool isConnected() const = 0;

	virtual void connect(CSteamID steamId) = 0;
	virtual void disconnect() = 0;

	virtual void update(double dt) = 0;

	/*
	* Simulates receiving message from server.
	* Use when message is designated to local client.
	 */
	virtual void onMessage_selfInvoke(DataStream packet) = 0;

	virtual void imguiNetworkStats() = 0;

};