#include "pch.h"
#include "PhysicsDebugConnector.h"
#include "ErrorLogger.h"

PhysicsDebugConnector::PhysicsDebugConnector()
{
	m_pvd = nullptr;
	m_transport = nullptr;

	m_port = 5425;
	m_timeout = 1000;
}

PhysicsDebugConnector::~PhysicsDebugConnector()
{
}

void PhysicsDebugConnector::init(physx::PxFoundation& foundation)
{
	m_pvd = PxCreatePvd(foundation);
	if (!m_pvd)
		ErrorLogger::log("PVD failed to be created");
}

void PhysicsDebugConnector::connect(std::string localIpPvdHost)
{
	m_transport = physx::PxDefaultPvdSocketTransportCreate(localIpPvdHost.c_str(), m_port, m_timeout);
	if (!m_pvd->connect(*m_transport, physx::PxPvdInstrumentationFlag::eALL))
		ErrorLogger::log("Failed establishing a connection to PVD");
}

void PhysicsDebugConnector::disconnect()
{
	m_pvd->disconnect();
}

void PhysicsDebugConnector::release()
{
	//physx::PxPvdTransport* transport = m_pvd->getTransport();

	if (m_pvd != nullptr) {
		m_pvd->release();
		std::cout << "Pvd released" << std::endl;
	}
	if (m_transport != nullptr) {
		m_transport->release();
		std::cout << "Transport released" << std::endl;
	}

	//if (transport != nullptr)
	//	transport->release();
}
