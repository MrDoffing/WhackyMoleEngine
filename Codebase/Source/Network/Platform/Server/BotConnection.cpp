#include "pch.h"
#include "BotConnection.h"

void BotConnection::_send(const DataStream& packet, bool reliable)
{
	// do nothing
}

bool BotConnection::receive(int& id, DataStream& packet)
{
	return false;
}

void BotConnection::disconnect()
{
	m_connected = false;
}

BotConnection::BotConnection(CSteamID id) :	
	I_Connection(ConnectorType::Bot),
	m_clientId(I_Connection::CreateClientID()),
	m_steamId(id),
	m_connected(true)
{
}
