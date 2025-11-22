#include "pch.h"
#include "Host_ServerConnection.h"
#include "HostConnection.h"

void Host_ServerConnection::connect(CSteamID steamId)
{
	m_isConnected = true;
	m_steamId = steamId;
	onConnect();
}

void Host_ServerConnection::disconnect()
{
	m_isConnected = false;
}

void Host_ServerConnection::update(float dt)
{
	if (isConnected()) {
		int id = 0;
		DataStream packet;
		while (HostConnection::retrieveLocalPacket(id, packet)) {
			if (id == -1) {
				// id reserved for client id
				// set client id
				packet >> m_clientId;
			}
			else {
				onMessage(id, packet);
			}
		}
	}
}

void Host_ServerConnection::onMessage_selfInvoke(DataStream packet)
{
	int id;
	packet >> id;
	if (id == -1) {
		// id reserved for client id
		// set client id
		packet >> m_clientId;
	}
	else {
		onMessage(id, packet);
	}
}

void Host_ServerConnection::_send(const DataStream& packet, bool reliable)
{
	if (packet.getDataSize() == 0 || packet.getDataPtr() == nullptr) {
		ErrorLogger::logError("Tried sending empty packet!");
		return;
	}
	HostConnection::deliverLocalPacket(packet, reliable);
}
