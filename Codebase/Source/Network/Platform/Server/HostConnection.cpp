#include "pch.h"
#include "HostConnection.h"

std::queue<DataStream> HostConnection::m_sentPackets;
std::queue<DataStream> HostConnection::m_receivedPackets;

std::mutex HostConnection::m_sendMtx;
std::mutex HostConnection::m_receiveMtx;

void HostConnection::_send(const DataStream& packet, bool reliable)
{
	if (packet.getDataSize() == 0 || packet.getDataPtr() == nullptr) {
		ErrorLogger::logError("Tried sending empty packet!");
		return;
	}
	m_sendMtx.lock();
	m_sentPackets.push(packet);
	m_sendMtx.unlock();
}

bool HostConnection::receive(int& id, DataStream& packet)
{
	m_receiveMtx.lock();
	bool retSuccess = false;
	if (!m_receivedPackets.empty()) {
		const DataStream& receivedPacket = m_receivedPackets.front();

		packet.clear();
		packet = receivedPacket;
		packet >> id;
		
		m_receivedPackets.pop();
		
		retSuccess = true;
	}
	m_receiveMtx.unlock();
	return retSuccess;
}

void HostConnection::disconnect()
{
	m_connected = false;
}

void HostConnection::deliverLocalPacket(const DataStream& packet, bool reliable)
{
	m_receiveMtx.lock();
	m_receivedPackets.push(packet);
	m_receiveMtx.unlock();
}

bool HostConnection::retrieveLocalPacket(int& id, DataStream& packet)
{
	m_sendMtx.lock();
	bool retSuccess = false;
	if (!m_sentPackets.empty()) {
		const DataStream& receivedPacket = m_sentPackets.front();

		packet.clear();
		packet = receivedPacket;
		packet >> id;

		m_sentPackets.pop();

		retSuccess = true;
	}
	m_sendMtx.unlock();
	return retSuccess;
}

HostConnection::HostConnection(CSteamID id) :
	I_Connection(ConnectorType::Host),
	m_clientId(I_Connection::CreateClientID()),
	m_steamId(id),
	m_connected(true)
{
}

HostConnection::~HostConnection()
{
	// clear global queues

	m_sendMtx.lock();
	while (!m_sentPackets.empty())
		m_sentPackets.pop();
	m_sendMtx.unlock();

	m_receiveMtx.lock();
	while (!m_receivedPackets.empty())
		m_receivedPackets.pop();
	m_receiveMtx.unlock();
}
