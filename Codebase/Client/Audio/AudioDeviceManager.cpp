#include "pch.h"
#include "AudioDeviceManager.h"
#include "ErrorLogger.h"
#include "AudioDebug.h"




std::vector<std::string> AudioDeviceManager::ParseDeviceList(const ALCchar* deviceStringList)
{
	std::vector<std::string> availableDevices;

	const char* deviceNames = (char*)deviceStringList;
	const char* currentChar = deviceNames;
	const char* nextChar = deviceNames + 1;
	int lenght = 0;

	while (currentChar && *currentChar != '\0' && nextChar && *nextChar != '\0') {
		availableDevices.push_back(currentChar);
		lenght = strlen(currentChar);
		currentChar += (lenght + 1);
		nextChar += (lenght + 2);
	}

	return availableDevices;
}

std::string AudioDeviceManager::RemoveOpenAlPrefix(const std::string& deviceName)
{
	std::string displayName = deviceName;

	static const std::string prefix = "OpenAL Soft on ";
	size_t position = std::string::npos;

	position = deviceName.find(prefix);
	if (position != std::string::npos)
	{
		displayName = deviceName.substr(prefix.size(), deviceName.size());
	}

	return displayName;
}

void AudioDeviceManager::updateAvailableDevices()
{
	m_availableDevices.clear();
	m_availableDevices = ParseDeviceList(alcGetString(NULL, ALC_ALL_DEVICES_SPECIFIER));

	for (unsigned int i = 0; i < m_availableDevices.size(); i++)
	{
		m_availableDevices[i] = RemoveOpenAlPrefix(m_availableDevices[i]);
	}
}

bool AudioDeviceManager::setDevice(const std::string& deviceName)
{
	bool deviceChanged = alcReopenDeviceSOFT(m_audioDevice, deviceName.c_str(), nullptr);
	if (deviceChanged)
	{
		ErrorLogger::log("Changed audio output device: \"" + m_selectedDeviceName + "\" -> \"" + deviceName + "\"");
		m_selectedDeviceName = deviceName;
	}
	else
	{
		ErrorLogger::logWarning("(AudioDeviceManager) Failed to change audio output device");
	}

	return deviceChanged;
}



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
		updateAvailableDevices();
		m_selectedDeviceName = m_availableDevices[0];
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



ALCdevice* AudioDeviceManager::getALCdevice()
{
	return m_audioDevice;
}

ALCcontext* AudioDeviceManager::getALCcontext()
{
	return m_audioContext;
}



std::vector<std::string> AudioDeviceManager::getAvailableDevices() const
{
	return m_availableDevices;
}



void AudioDeviceManager::ImGuiProperties()
{
	static std::string currentItem = m_selectedDeviceName;
	bool selected = false;

	if (ImGui::BeginCombo("Audio output devices", currentItem.c_str()))
	{
		for (unsigned int i = 0; i < m_availableDevices.size(); i++)
		{
			selected = (currentItem == m_availableDevices[i]);
			if (ImGui::Selectable(m_availableDevices[i].c_str(), selected))
			{
				currentItem = m_availableDevices[i];
				setDevice(m_availableDevices[i]);
			}
		}
		ImGui::EndCombo();
	}

	m_selectedDeviceName = currentItem;

	std::string deviceText = "Current audio output device: " + m_selectedDeviceName;
	ImGui::Text(deviceText.c_str());
}
