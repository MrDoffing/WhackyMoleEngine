#pragma once
#include "AttenuationFunctions.h"
#include "SoundData.h"
#include "EffectMixer.h"
#include "AudioDebug.h"
#include "AudioFileManager.h"
#include "AudioDeviceManager.h"
#include "SoundInstance.h"

class AudioController 
{
private:
	friend class Sound;

	// -- Private Variables --
	static AudioController m_this;
	std::mutex m_mtx;

	EffectMixer* m_effectMixer = nullptr;
	AudioFileManager m_audioFileManager;
	AudioDeviceManager m_audioDeviceManager;

	ALuint m_effectSlot = 0;
	ALuint m_effect = 0;

	const float m_maxGain = 2.0f;
	const float m_minGain = 0.0f;

	float m_masterVolume = 0.5f;
	float m_musicVolume = 1.0f;
	float m_effectsVolume = 1.0f;

	std::vector<SoundInstance> m_playlist;
	std::vector<SoundInstance> m_deletedSounds;   // Used for debuging in ImGui

	// -- Private Functions --
	std::shared_ptr<SoundID> createSoundInstance(const SoundData& data);
	void deleteSound(unsigned int index);
	void getPresentationOrder(const std::vector<SoundInstance>& instances, std::vector<int>& presentationOrder);

	SoundID generateID();

	AudioController();

public:
	~AudioController();

	static AudioController* getInstance();

	void initilize();

	void setMasterVolume(float value);
	float getMasterVolume() const;
	void setMusicVolume(float value);
	float getMusicVolume() const;
	void setEffectsVolume(float value);
	float getEffectsVolume() const;

	float3 getListenerPosition() const;
	float3 getListenerForward() const;
	float3 getListenerRigth() const;
	float3 getListenerUp() const;

	void update(double dt);

	// Clears all sounds
	void flush();
	// Clears all sounds of a specific sound type
	void flush(SoundType type);

	void setEffectMixer(EffectMixer* effectMixer);

	// This function is used to quickly and easily play a simple sound once without any special effects.
	// For more complex sounds use the Sound class 
	void quickPlay(std::string sound, float volume = 1.0f, float pitch = 1.0f);
	// This function is used to quickly and easily play a simple 3D sound once with some basic default
	// values set for sound and obstruction attenuation. Position is also an absolute position in the
	// world and not relative to the listener. For more control and complexity use the Sound class.
	void quickPlay3D(std::string sound, float3 position, float volume = 1.0f, float pitch = 1.0f, float cullingThreshold = 0.01f);

	// Sets the named device to current audio output device. To get available devices by name, use 
	// the function getAvailableDevices
	void setAudioDevice(const std::string& deviceName);
	// Gets a vector containing the names of the available audio output devices
	std::vector<std::string> getAvailableDevices() const;

	void imGuiProperties(float dt);
};
