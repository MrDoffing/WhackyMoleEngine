#pragma once
#include "SoundData.h"

class SoundInstance
{
private:
	friend class AudioController;

	SoundData m_data;

	SoundID m_id = 0;		// not needed, only need source?
	ALuint m_source = 0;
	float m_instanceVolume = 1.0f;
	float m_instancePitch = 1.0f;

	float m_obstruction = 0.0f;

	float m_debugDeleteTimer = 5.0f; // Used for debuging
	float m_distance = 0.0f; // Temp
	float m_currentTimeOffset = 0.0f; // Temp?

	SoundInstance(const SoundData& data, ALuint buffer, SoundID id);

	void clearModifiers(float masterVolume, float effectsVolume, float musicVolume);
	void applyAttenuation(const float3& listenerPosition);
	void applyMuffle(float maxObstructionDistance);

	void printImGuiText(bool deleted);
	bool updateDeleteTimer(float dt);

public:

	~SoundInstance();
	void release();

	void play();
	void pause();
	void stop();
	ALuint getSource() const;
	ALenum getState() const;
	void setLooping(bool looping);
	void setTimeOffset(float time);
	float getTimeOffset() const;

	void setVolume(float volume);
	float getVolume() const;
	void setPitch(float pitch);
	float getpitch() const;
	void setPosition(float3 position, bool relative);
	float3 getPosition() const;
	void setAttenuation(const AttenuationModel& model);
	void setOcclusionMuffle(float minVolume, float minPitch);
	void setEffects(bool enable);
	//void fadeIn(double time);
	//void fadeOut(double time);
	bool isPlaying() const;
	bool isLooping() const;
	bool isRelative() const;
	bool isEffectsEnabled() const;

	void setObstruction(float obstruction); // make private and EnvironmentalAudioManager frien of SoundInstance?

};

