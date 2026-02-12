#pragma once

class AudioDeviceManager
{
private:
	LPALCREOPENDEVICESOFT alcReopenDeviceSOFT = nullptr;

	std::vector<std::string> m_availableDevices;
	std::string m_selectedDeviceName;

	ALCdevice* m_audioDevice = nullptr;
	ALCcontext* m_audioContext = nullptr;

	std::vector<std::string> ParseDeviceList(const ALCchar* deviceStringList);
	std::string RemoveOpenAlPrefix(const std::string& deviceName);
	void updateAvailableDevices();

public:
	AudioDeviceManager();
	~AudioDeviceManager();

	bool initialize();
	void release();

	ALCdevice* getALCdevice();
	ALCcontext* getALCcontext();

	bool setDevice(const std::string& deviceName);
	std::vector<std::string> getAvailableDevices() const;

	void ImGuiProperties();
};

