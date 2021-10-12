#pragma once

class PvdConnector
{
private:
	physx::PxPvd* m_pvd;

	unsigned int m_port;	// port number
	unsigned int m_timeout;	// Number of milliseconds before connection timeout

	// ImGui related variables
	std::string m_inputStr;
	bool m_ImGuiActive;

public:
	PvdConnector();
	~PvdConnector();

	void updateImGui();
	physx::PxPvd* getPvd() const;

	void init(physx::PxFoundation& foundation);
	void connect(std::string pvdHost = "127.0.0.1");
	void disconnect();
	void release();
};

