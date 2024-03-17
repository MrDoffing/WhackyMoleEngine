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
	m_deviceDisplayNames.clear();

	m_availableDevices = ParseDeviceList(alcGetString(NULL, ALC_ALL_DEVICES_SPECIFIER));

	for (unsigned int i = 0; i < m_availableDevices.size(); i++)
	{
		m_deviceDisplayNames.push_back(RemoveOpenAlPrefix(m_availableDevices[i]));
	}
}

bool AudioDeviceManager::setDevice(const std::string& deviceName)
{
	bool deviceChanged = alcReopenDeviceSOFT(m_audioDevice, deviceName.c_str(), nullptr);
	if (deviceChanged)
	{
		ErrorLogger::log("Changed audio output device: \"" + RemoveOpenAlPrefix(m_deviceName) + "\" -> \"" + RemoveOpenAlPrefix(deviceName) + "\"");
		m_deviceName = deviceName;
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
		m_deviceName = alcGetString(NULL, ALC_ALL_DEVICES_SPECIFIER);
		updateAvailableDevices();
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

		updateAvailableDevices();
		if (m_defaultDevice && !m_availableDevices.empty() && m_availableDevices[0] != m_deviceName)
		{
			deviceChanged = setDevice(m_availableDevices[0].c_str());
		}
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



std::vector<std::string> AudioDeviceManager::getAvailableDevices() const
{
	return m_deviceDisplayNames;
}



void AudioDeviceManager::ImGuiProperties()
{
	static const std::string defaultDevice = "Default";
	static std::string currentItem = defaultDevice; //RemoveOpenAlPrefix(m_deviceName);
	std::vector<std::string> items = m_deviceDisplayNames;
	items.push_back(defaultDevice);

	if (ImGui::BeginCombo("Audio output devices", currentItem.c_str()))
	{
		for (unsigned int i = 0; i < items.size(); i++)
		{
			bool selected = (currentItem == items[i]);
			if (ImGui::Selectable(items[i].c_str(), selected))
			{
				currentItem = items[i];

				if (currentItem != defaultDevice)
				{
					setDevice(m_availableDevices[i]);
				}

				/*if (selected)
				{
					ImGui::SetItemDefaultFocus();
				}*/
			}
		}
		ImGui::EndCombo();
	}

	std::string deviceText = "Current audio output device: " + m_deviceName;
	ImGui::Text(deviceText.c_str());

	m_defaultDevice = (currentItem == defaultDevice);



	if (ImGui::Button("Print devices"))
	{
		updateAvailableDevices();
		for (unsigned int i = 0; i < m_availableDevices.size(); i++)
		{
			ErrorLogger::log(m_availableDevices[i]);
		}
	}


}
