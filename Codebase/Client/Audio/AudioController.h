#pragma once
#include "AttenuationFunctions.h"
#include "SoundEvents.h"
#include "SoundData.h"

// This class only exists to prevent circular dependencies between
// AudioController and SoundOcclusion.
class SoundOcclusionBase
{
public:
	virtual void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) = 0;
	virtual void enableEffects(bool effects) = 0;
};

class AudioController 
{
private:
	// -- Private Structs --
	struct SoundTemplate
	{
		ALuint buffer = 0;
		std::string name;
	};

private:
	// -- Private Variables --
	static AudioController m_this;
	SoundOcclusionBase* m_sob = nullptr;
	SoundID m_idBank = 0;
	std::mutex m_mtx;

	bool effectsEnabled = true;

	const std::string m_pre_path = "Assets/Sounds/";
	const std::string m_fileEnding = ".wav";

	ALCdevice* m_audioDevice;
	ALCcontext* m_audioContext;

	const float m_maxGain = 2.0f;
	const float m_minGain = 0.0f;

	static const unsigned int numOfBuffers = 4;
	static const unsigned int bufferSize = 65536;

	float m_masterVolume = 1.0f;
	float m_musicVolume = 0.5f;
	float m_effectsVolume = 0.5f;

	std::vector<SoundTemplate> m_library;
	std::vector<std::shared_ptr<SoundData>> m_playlist;
	std::vector<std::shared_ptr<SoundEvent>> m_eventQueue;

	// Obstruction muffle
	float m_maxObstructionDistance = 5.0f;
	float m_pitchMuffleMin = 0.5f;
	float m_volumeMuffleMin = 0.5f;

	// -- Private Functions --
	int findID(SoundID id) const;
	int findEffect(std::string sound) const;
	void deleteSoundData(unsigned int index);
	bool load(std::string sound);
	unsigned int loadStream(sf::InputSoundFile& file, ALuint buffer, bool loop);
	void updateStream(std::shared_ptr<SoundData> soundData);
	ALuint readFile(const std::string& path);

	void resetModifiedValues(std::shared_ptr<SoundData> data);
	void setSoundAttenuation(std::shared_ptr<SoundData> data);
	void setMuffle(std::shared_ptr<SoundData> data);

	SoundID genID();

	std::string convertErrorCode(ALenum errorCode);
	void printAlError();

	AudioController();

public:
	~AudioController();

	static AudioController* getInstance();

	void setMasterVolume(float value);
	float getMasterVolume() const;
	void setMusicVolume(float value);
	float getMusicVolume() const;
	void setEffectsVolume(float value);
	float getEffectsVolume() const;

	float3 getListenerPosition() const;
	float3 getListenerForward() const;
	float3 getListenerUp() const;

	void update(double dt);

	// Clears playlist
	void flush();

	// No need to call this function, it is mainly used by Sound objects
	std::weak_ptr<SoundData> createSoundData(std::string sound, SoundType type = SoundType::Effect, bool streamAudio = false);
	void pushSoundEvent(std::shared_ptr<SoundEvent> soundEvent);
	void setSoundOcclusion(SoundOcclusionBase* sob);

	// This function is used to quickly and easily play a simple sound once without any special effects.
	// For more complex sounds use the Sound class 
	void quickPlay(std::string sound, float volume = 1.0f, float pitch = 1.0f);
	// This function is used to quickly and easily play a simple 3D sound once with some basic default
	// values set for sound and obstruction attenuation. Position is also an absolute position in the
	// world and not relative to the listener. For more control and complexity use the Sound class.
	void quickPlay3D(std::string sound, float3 position, float volume = 1.0f, float pitch = 1.0f);
};
