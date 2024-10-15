#include "pch.h"
#include "ClientManagerLocal.h"
#include "HostConnection.h"

void ClientManagerLocal::connect(CSteamID steamId)
{
	m_isConnected = true;
	m_steamId = steamId;
}

void ClientManagerLocal::disconnect()
{
	m_isConnected = false;
}

void ClientManagerLocal::update(double dt)
{
	if (isConnected()) {
		int id = 0;
		DataStream packet;
		while (HostConnection::retrieveLocalPacket(id, packet)) {
			if (id == -1) {
				// id reserved for client id
				// set client id
				// ...
				// Note: self invoke will not allow to overwrite client id!
			}
			else {
				onMessage(id, packet);
			}
		}
	}
}

void ClientManagerLocal::onMessage_selfInvoke(DataStream packet)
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

void ClientManagerLocal::_send(const DataStream& packet, bool reliable)
{
	if (packet.getDataSize() == 0 || packet.getDataPtr() == nullptr) {
		LOG_ERROR("Tried sending empty packet!");
		return;
	}
	HostConnection::deliverLocalPacket(packet, reliable);
}
