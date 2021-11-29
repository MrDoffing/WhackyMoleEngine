#pragma once
#include "AttenuationFunctions.h"

typedef size_t SoundID;

class AudioController 
{
public:
	enum SoundType 
	{
		Music,
		Effect
	};

private:
	// -- Private Structs --
	struct SoundTemplate
	{
		ALuint buffer = 0;
		std::string name;
	};

	struct SoundInstance
	{
		// General
		ALuint source = 0;
		SoundType type = SoundType::Effect;
		SoundID id = 0;
		float volume = 1.0f;
		float pitch = 1.0f;
		bool persistent = false;

		// Streaming buffers
		bool streamActive = false;
		std::shared_ptr<sf::InputSoundFile> fileStream;
		std::vector<ALuint> buffers;
		bool looping = false;

		// Sound obstruction
		float obstruction = 0.0f;

		// Attenuation
		atnFuncPtr attenuationModel = linearAttenuation;
		float rolloff = 0.0f, offset = 1.0f;
		bool clamp = false;
		float clampMax = 1.0f, clampMaxEnd = 0.0f, clampMin = 0.0f, clampMinStart = 10.0f;

	};

	struct SoundEvent
	{
		SoundID id = 0;
		bool update(double dt)
		{
			AudioController* ac = AudioController::getInstance();
			int index = ac->findID(id);
			if (index != -1)
				return update_event(dt, &ac->m_playlist[index]);
			else
				return true;
		}
		virtual bool update_event(double dt, SoundInstance* instance) = 0;
	};

	struct EventFadeIn : SoundEvent
	{
		double timer = 0;
		double timerMax = 0;
		bool update_event(double dt, SoundInstance* instance)
		{
			AudioController* ac = AudioController::getInstance();
			timer = Clamp<double>(timer - dt, 0, timerMax);
			instance->volume = 1 - (float)(timer / timerMax);
			ac->updateInstanceVolume(instance);
			return (timer == 0);
		}
		EventFadeIn(SoundID _id, double time)
		{
			id = _id;
			timerMax = time;
			timer = timerMax;
		}
	};

	struct EventFadeOut : SoundEvent
	{
		double timer = 0;
		double timerMax = 0;
		bool update_event(double dt, SoundInstance* instance)
		{
			AudioController* ac = AudioController::getInstance();
			timer = Clamp<double>(timer - dt, 0, timerMax);
			instance->volume = (float)(timer / timerMax);
			ac->updateInstanceVolume(instance);
			if (timer == 0)
			{
				ac->pause(id);
				return true;
			}
			return false;
		}
		EventFadeOut(SoundID _id, double time)
		{
			id = _id;
			timerMax = time;
			timer = timerMax;
		}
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
	std::vector<SoundInstance> m_playlist;
	std::vector<std::shared_ptr<SoundEvent>> m_events;

	// Attenuation
	atnFuncPtr m_modelFunctions[3] = {reciprocalExponentialAttenuation, exponentialAttenuation, linearAttenuation};
	const char* m_modelNames[3] = {"Reciprocal Exponential", "Exponential" , "Linear"};
	float m_distance = 0.0f, m_rolloff = 0.02f, m_offset = 0.0f;
	float m_clampMax = 1.0f, m_clampMin = 0.0f, m_clampMaxEnd = 1.0f, m_clampMinStart = 15.0f;
	bool m_clamp = true;
	int m_selectedModel = 0;
	float m_plotZoom = 2.0f;

	// Obstruction muffle
	float m_maxObstructionDistance = 5.0f;
	float m_pitchMuffleMin = 0.45f;
	float m_volumeMuffleMin = 0.5f;

	// -- Private Functions --
	int findID(SoundID id) const;
	int findEffect(std::string sound) const;
	bool load(std::string sound);
	unsigned int loadStream(std::shared_ptr<sf::InputSoundFile> file, ALuint buffer, bool loop);
	void updateStream(SoundInstance& instance);
	ALuint readFile(const std::string& path);

	float getVolume(SoundType type) const;
	void updatePlaylistVolumes();
	void updateInstanceVolume(SoundInstance* instance);
	void updateAttenuation(SoundInstance& instance);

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

	void update(double dt);

	/* Clears playlist */
	void flush();

	/* This function creates a sound and returns an ID that is used to play and modify the sound.
	If persist is false the sound will be deleted when it have stoped playing, while if it is true
	the sound will keep existing and can be replayed with the ID untile deleteSound or flush is 
	called. */
	SoundID createSound(std::string sound, bool persist = false, AudioController::SoundType type = SoundType::Effect);
	void deleteSound(SoundID id);
	void play(SoundID id, bool repeat = false);
	void pause(SoundID id);

	/* Offset sets the time (in seconds) where the audio will start playing from */
	void timeOffset(SoundID id, float time);
	float getTimeOffset(SoundID id) const;
	void setVolume(SoundID id, float value);
	void setPitch(SoundID id, float value);

	/* The relative bool specifies if the position for the sound should be relative to the listener
	or be an absolute position in the world. */
	void setPosition(SoundID id, float3 position, bool relative = false);

	/* This function sets the attenuation for a given sound. attenuationModel is a function pointer 
	pointing to a function that will be used to calculate the attenuation. The attenuationModel 
	takes two values; rolloff and offset which define how fast the sound dissipates and some offset 
	from the y-axis. */
	void setAttenuation(SoundID id, atnFuncPtr attenuationModel, float rolloff, float offset, 
		bool clamp = false, float maxClamp = 1.0f, float minClamp = 0.0f, float maxClampEnd = 0.0f, float minClampStart = 30.0f);

	void setObstruction(SoundID id, float obstruction);

	void fadeOut(SoundID id, double time);
	void fadeIn(SoundID id, double time);
	bool isListed(SoundID id) const;
	bool isPlaying(SoundID id) const;

};
