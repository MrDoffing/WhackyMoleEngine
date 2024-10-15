#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"
#include "I_PacketSender.h"

class I_Connection : public I_PacketSender
{
private:
	static uint64 m_clientIdCounter;

protected:
	static ClientID CreateClientID();

	virtual void _send(const DataStream& packet, bool reliable = true) override = 0;

public:
	virtual ClientID getClientId() const = 0;
	virtual CSteamID getSteamId() const = 0;
	virtual HSteamNetConnection getConnectionHandle() const = 0;

	virtual bool isConnected() = 0;

	virtual bool receive(int& id, DataStream& packet) = 0;

	virtual void disconnect() = 0;
};
