#pragma once
#include "NetworkUtility.h"
#include "isteamnetworkingsockets.h"
#include "I_Connection.h"

class HostConnection : public I_Connection
{
private:
	static std::queue<DataStream> m_sentPackets; // Host to Client packets
	static std::queue<DataStream> m_receivedPackets; // Client to Host packets

	ClientID m_clientId;
	CSteamID m_steamId;
	const HSteamNetConnection m_hConn = k_HSteamNetConnection_Invalid;
	bool m_connected = false;

	static std::mutex m_sendMtx; // different threads may send and receive. Need to make thread safe!
	static std::mutex m_receiveMtx; // different threads may send and receive. Need to make thread safe!

private:
	void _send(const DataStream& packet, bool reliable = true) override;

public:
	ClientID getClientId() const override { return m_clientId; }
	CSteamID getSteamId() const override { return m_steamId; }
	HSteamNetConnection getConnectionHandle() const override { return m_hConn; }

	bool isConnected() override { return m_connected; }

	bool receive(int& id, DataStream& packet) override;

	void disconnect() override;

	// Deliveres packet to host connection.
	static void deliverLocalPacket(const DataStream& packet, bool reliable = true);
	// Retrieves packet from host connection.
	static bool retrieveLocalPacket(int& id, DataStream& packet);

	HostConnection(CSteamID id);
	~HostConnection();
};