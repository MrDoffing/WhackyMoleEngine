#pragma once

class PvdConnector
{
private:
	physx::PxPvd* m_pvd;
	physx::PxPvdTransport* m_transport;

	unsigned int m_port;	// port number
	unsigned int m_timeout;	// Number of milliseconds before connection timeout

public:
	PvdConnector();
	~PvdConnector();

	physx::PxPvd* getPvd() const;

	void init(physx::PxFoundation& foundation);
	void connect(std::string localIpPvdHost = "127.0.0.1");
	void disconnect();
	void release();
};

