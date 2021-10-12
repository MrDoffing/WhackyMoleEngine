#include "pch.h"
#include "PvdConnector.h"
#include "ErrorLogger.h"
#include "IOHandler.h"

PvdConnector::PvdConnector()
{
	m_pvd = nullptr;

	m_port = 5425;
	m_timeout = 1000;

	m_inputStr = "127.0.0.1";
	m_ImGuiActive = false;
}

PvdConnector::~PvdConnector()
{
}

void PvdConnector::updateImGui()
{
	if (IO::keyPressed(DirectX::Keyboard::D1))
		m_ImGuiActive = !m_ImGuiActive;

	if (m_ImGuiActive)
	{
		if (ImGui::Begin("Pvd Connector"))
		{
			ImGui::InputText("Pvd Host", &m_inputStr, ImGuiInputTextFlags_EnterReturnsTrue);
			if (ImGui::Button("Connect"))
				connect(m_inputStr);
			if (ImGui::Button("Disconnect"))
				disconnect();
		}
		ImGui::End();
	}
}

physx::PxPvd* PvdConnector::getPvd() const
{
	return m_pvd;
}

void PvdConnector::init(physx::PxFoundation& foundation)
{
	m_pvd = PxCreatePvd(foundation);
	if (!m_pvd)
		ErrorLogger::log("PVD failed to be created");
}

// Try to connect to the pvd, pvdHost is the local ip of the device hosting the pvd software
void PvdConnector::connect(std::string pvdHost)
{
	if (m_pvd->isConnected())
		m_pvd->disconnect();

	physx::PxPvdTransport* transport = m_pvd->getTransport();

	if (transport != nullptr) {
		transport->release();
	}

	transport = physx::PxDefaultPvdSocketTransportCreate(pvdHost.c_str(), m_port, m_timeout);
	if (!m_pvd->connect(*transport, physx::PxPvdInstrumentationFlag::eALL))
		ErrorLogger::log("Failed establishing a connection to PVD");
}

void PvdConnector::disconnect()
{
	m_pvd->disconnect();
}

// Releases allocated resources, this function have to be called after PxPhysics->release() but before PxFoundation->release()
void PvdConnector::release()
{
	physx::PxPvdTransport* transport = m_pvd->getTransport();

	if (m_pvd != nullptr)
		m_pvd->release();

	if (transport != nullptr)
		transport->release();
}
