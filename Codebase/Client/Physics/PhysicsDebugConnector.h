#pragma once

class PhysicsDebugConnector
{
private:
	physx::PxPvd* m_pvd;
	physx::PxPvdTransport* m_transport;

	unsigned int m_port;	// port number
	unsigned int m_timeout;	// Number of milliseconds before connection timeout

public:
	PhysicsDebugConnector();
	~PhysicsDebugConnector();

	void init(physx::PxFoundation& foundation);
	void connect(std::string localIpPvdHost = "127.0.0.1");
	void disconnect();
	void release();
};

