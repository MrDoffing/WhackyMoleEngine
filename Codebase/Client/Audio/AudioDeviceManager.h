#pragma once

class AudioDeviceManager
{
private:
	LPALCREOPENDEVICESOFT alcReopenDeviceSOFT;

	std::vector<std::string> m_availableDevices;
	std::vector<std::string> m_deviceDisplayNames;

	std::string m_deviceName;
	ALCdevice* m_audioDevice = nullptr;
	ALCcontext* m_audioContext = nullptr;

	const double m_updateTime = 1.0;
	double m_currentTime = 0.0;

	std::vector<std::string> ParseDeviceList(const ALCchar* deviceStringList);
	std::string RemoveOpenAlPrefix(const std::string& deviceName);
	void updateAvailableDevices();

public:
	AudioDeviceManager();
	~AudioDeviceManager();

	void initilize();
	void release();
	bool update(double dt);

	ALCdevice* getALCdevice();
	ALCcontext* getALCcontext();

	std::vector<std::string> getAvailableDevices() const;

	void ImGuiProperties();
};

