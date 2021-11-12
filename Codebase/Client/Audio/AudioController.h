#pragma once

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
	static AudioController m_this;
	SoundID m_idBank = 0;

	const std::string m_pre_path = "Assets/Sounds/";
	const std::string m_fileEnding = ".wav";

	ALCdevice* m_audioDevice;
	ALCcontext* m_audioContext;

	const float maxGain = 2.0f;
	const float minGain = 0.0f;

	//std::unique_ptr<DirectX::AudioEngine> m_audioEngine;

	float m_masterVolume = 1.0f;
	float m_musicVolume = 0.5f;
	float m_effectsVolume = 0.5f;

	struct SoundTemplate 
	{
		//std::unique_ptr<DirectX::SoundEffect> effect;
		ALuint buffer = 0;
		std::string name;
	};
	std::vector<SoundTemplate> m_library;
	struct SoundInstance 
	{
		//std::unique_ptr<DirectX::SoundEffectInstance> instance;
		ALuint source = 0;
		SoundType type = SoundType::Effect;
		SoundID id = 0;
		float volume = 1;
	};
	std::vector<SoundInstance> m_playlist;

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
				ac->stop(id);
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
	std::vector<std::shared_ptr<SoundEvent>> m_events;

	// -- Private Functions --
	int findID(SoundID id);
	int findEffect(std::string sound);
	bool load(std::string sound);
	ALuint readFile(const std::string& path);

	float getVolume(SoundType type) const;
	void updatePlaylistVolumes();
	void updateInstanceVolume(SoundInstance* instance);

	SoundID genID();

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

	void update(double dt);

	/* Clears playlist */
	void flush();

	SoundID play(std::string sound, bool relative = true, bool repeat = false, AudioController::SoundType type = SoundType::Effect);
	//SoundID play3D(string sound, AudioController::SoundType type = SoundType::Effect, bool repeat = false);
	//void scaleVolumeByDistance(SoundID id, float distance, float min = 1, float max = 50);
	void setVolume(SoundID id, float value);
	void setPitch(SoundID id, float value);
	void setPosition(SoundID id, float3 position);
	void setListenerPosition(float3 position);
	void setListenerOrientation(float3 up, float3 at);
	//void setPan(SoundID id, float value);
	void fadeOut(SoundID id, double time);
	void fadeIn(SoundID id, double time);
	void stop(SoundID id);
	bool isListed(SoundID id);

};
