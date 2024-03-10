#include "pch.h"
#include "AudioDeviceManager.h"
#include "ErrorLogger.h"
#include "AudioDebug.h"



AudioDeviceManager::AudioDeviceManager()
{
}

AudioDeviceManager::~AudioDeviceManager()
{
}



void AudioDeviceManager::initilize()
{
	m_audioDevice = alcOpenDevice(nullptr);
	if (!m_audioDevice)
	{
		ErrorLogger::logError("(AudioController) initilized failed to find a audio device");
	}
	else
	{
		m_deviceName = alcGetString(NULL, ALC_ALL_DEVICES_SPECIFIER);
	}

	m_audioContext = alcCreateContext(m_audioDevice, nullptr);
	if (!m_audioContext)
	{
		ErrorLogger::logError("(AudioController) initilized failed to create an audio context");
	}

	if (!alcMakeContextCurrent(m_audioContext))
	{
		ErrorLogger::logError("(AudioController) initilized failed to set audio context current");
	}

	alcReopenDeviceSOFT = (LPALCREOPENDEVICESOFT)alCallReturn(alGetProcAddress, "alcReopenDeviceSOFT");
}

void AudioDeviceManager::release()
{
	alcMakeContextCurrent(nullptr);
	alcDestroyContext(m_audioContext);
	alcCloseDevice(m_audioDevice);
}

bool AudioDeviceManager::update(double dt)
{
	bool deviceChanged = false;

	m_currentTime += dt;
	if (m_currentTime >= m_updateTime)
	{
		m_currentTime -= m_updateTime;
		
		//std::string deviceName = (ALCchar*)alcCallReturn(m_audioDevice, alcGetString, NULL, ALC_ALL_DEVICES_SPECIFIER);
		std::string deviceName = alcGetString(NULL, ALC_ALL_DEVICES_SPECIFIER);
		if (deviceName != m_deviceName)
		{
			if (alcReopenDeviceSOFT(m_audioDevice, deviceName.c_str(), nullptr))
			{
				ErrorLogger::log("*************** CHANGED AUDIO DEVICE ******************");
				m_deviceName = deviceName;
				deviceChanged = true;
			}
			else
			{
				ErrorLogger::log("*************** FAILED CHANGED AUDIO DEVICE ******************");
			}
		}

		/*ALCdevice* device = (ALCdevice*)alcCallReturn(m_audioDevice, alcOpenDevice, nullptr);
		
		if (device != nullptr && device != m_audioDevice)
		{
			ErrorLogger::logError("*************** New audio device detected ***************");

			release();

			m_audioDevice = device;
			if (!m_audioDevice)
			{
				ErrorLogger::logError("(AudioController) initilized failed to find a audio device");
			}

			m_audioContext = alcCreateContext(m_audioDevice, nullptr);
			if (!m_audioContext)
			{
				ErrorLogger::logError("(AudioController) initilized failed to create an audio context");
			}

			if (!alcMakeContextCurrent(m_audioContext))
			{
				ErrorLogger::logError("(AudioController) initilized failed to set audio context current");
			}
		}*/
	}

	return deviceChanged;
}



ALCdevice* AudioDeviceManager::getALCdevice()
{
	return m_audioDevice;
}

ALCcontext* AudioDeviceManager::getALCcontext()
{
	return m_audioContext;
}

void AudioDeviceManager::ImGuiProperties()
{
	std::string deviceText = "Current audio output device: " + m_deviceName;
	ImGui::Text(deviceText.c_str());
}
