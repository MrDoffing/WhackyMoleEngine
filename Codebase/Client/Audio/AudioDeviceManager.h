#pragma once

class AudioDeviceManager
{
private:
	LPALCREOPENDEVICESOFT alcReopenDeviceSOFT;

	std::string m_deviceName;
	ALCdevice* m_audioDevice = nullptr;
	ALCcontext* m_audioContext = nullptr;

	const double m_updateTime = 1.0;
	double m_currentTime = 0.0;

public:
	AudioDeviceManager();
	~AudioDeviceManager();

	void initilize();
	void release();
	bool update(double dt);

	ALCdevice* getALCdevice();
	ALCcontext* getALCcontext();

	void ImGuiProperties();
};

