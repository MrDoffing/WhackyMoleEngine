#pragma once
#include "ClientID.h"
#include "isteamnetworkingsockets.h"
#include "I_PacketSender.h"

enum class ConnectorType {
	Host,
	Client,
	Bot
};

class I_Connection : public I_PacketSender
{
private:
	static uint64 m_clientIdCounter;
	ConnectorType m_connectorType;

protected:
	static ClientID CreateClientID();

	virtual void _send(const DataStream& packet, bool reliable = true) override = 0;

public:
	ConnectorType getConnectorType() const { return m_connectorType; }

	virtual ClientID getClientId() const = 0;
	virtual CSteamID getSteamId() const = 0;
	virtual HSteamNetConnection getConnectionHandle() const = 0;

	virtual bool isConnected() = 0;

	virtual bool receive(int& id, DataStream& packet) = 0;

	virtual void disconnect() = 0;

	I_Connection(ConnectorType connectorType) : m_connectorType(connectorType) {}
};
