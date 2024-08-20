#include "pch.h"
#include "HostConnection.h"

std::queue<DataStream> HostConnection::m_sentPackets;
std::queue<DataStream> HostConnection::m_receivedPackets;

void HostConnection::_send(DataStream& packet, bool reliable)
{
	m_sentPackets.push(packet);
}

bool HostConnection::receive(int& id, DataStream& packet)
{
	if (!m_receivedPackets.empty()) {
		const DataStream& receivedPacket = m_receivedPackets.front();

		packet.clear();
		packet = receivedPacket;
		packet >> id;
		
		m_receivedPackets.pop();
		
		return true;
	}
	return false;
}

void HostConnection::disconnect()
{
	m_connected = false;
}

void HostConnection::deliverLocalPacket(DataStream& packet, bool reliable)
{
	m_receivedPackets.push(packet);
}

bool HostConnection::retrieveLocalPacket(int& id, DataStream& packet)
{
	if (!m_sentPackets.empty()) {
		const DataStream& receivedPacket = m_sentPackets.front();

		packet.clear();
		packet = receivedPacket;
		packet >> id;

		m_sentPackets.pop();

		return true;
	}
	return false;
}

HostConnection::HostConnection(CSteamID id) :
	m_clientId(I_Connection::CreateClientID()),
	m_steamId(id),
	m_connected(true)
{
}
