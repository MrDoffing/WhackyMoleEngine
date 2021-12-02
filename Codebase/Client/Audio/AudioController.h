#pragma once
#include "AttenuationFunctions.h"
#include "SoundData.h"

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
	SoundID m_idBank = 0;
	std::mutex m_mtx;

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

	float test = 0.0f;

	std::vector<SoundTemplate> m_library;
	std::vector<std::shared_ptr<SoundData>> m_playlist;

	// Attenuation
	AttenuationFunction m_modelFunctions[3] = {reciprocalExponentialAttenuation, exponentialAttenuation, linearAttenuation};
	const char* m_modelNames[3] = {"Reciprocal Exponential", "Exponential" , "Linear"};
	float m_distance = 0.0f, m_rolloff = 0.02f, m_offset = 0.0f;
	float m_clampMax = 1.0f, m_clampMin = 0.0f, m_clampMaxEnd = 1.0f, m_clampMinStart = 15.0f;
	bool m_clamp = true;
	int m_selectedModel = 0;
	float m_plotZoom = 2.0f;

	// Obstruction muffle
	float m_maxObstructionDistance = 5.0f;
	float m_pitchMuffleMin = 0.5f;
	float m_volumeMuffleMin = 0.5f;

	// -- Private Functions --
	int findID(SoundID id) const;
	int findEffect(std::string sound) const;
	bool load(std::string sound);
	unsigned int loadStream(std::shared_ptr<sf::InputSoundFile> file, ALuint buffer, bool loop);
	void updateStream(std::shared_ptr<SoundData> soundData);
	ALuint readFile(const std::string& path);

	SoundID genID();

	std::string convertErrorCode(ALenum errorCode);
	void printAlError();

	AudioController();

public:
	~AudioController();

	static AudioController* getInstance();

	void imgui_properties();

	void setMasterVolume(float value);
	float getMasterVolume() const;
	void setMusicVolume(float value);
	float getMusicVolume() const;
	void setEffectsVolume(float value);
	float getEffectsVolume() const;

	float getMaxGain() const;
	float getMinGain() const;

	float3 getListenerPosition() const;
	float3 getListenerForward() const;
	float3 getListenerUp() const;

	void update(double dt);

	/* Clears playlist */
	void flush();

	/* This function creates a sound and returns an ID that is used to play and modify the sound.
	If persist is false the sound will be deleted when it have stoped playing, while if it is true
	the sound will keep existing and can be replayed with the ID untile deleteSound or flush is 
	called. */
	//SoundID createSound(std::string sound, bool persist = false, SoundType type = SoundType::Effect);

	std::weak_ptr<SoundData> createSound(std::string sound, SoundType type = SoundType::Effect, bool streamAudio = false);
};
