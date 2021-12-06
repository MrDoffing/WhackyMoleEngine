#pragma once
#include "SoundData.h"

class Sound
{
private:
	std::weak_ptr<SoundData> m_data;

public:
	Sound(std::string sound, SoundType type = SoundType::Effect, bool streamAudio = false);
	Sound();
	~Sound();

	void createSound(std::string sound, SoundType type = SoundType::Effect, bool streamAudio = false);

	void play(bool loop = false);
	void pause();

	// This function sets an offset from 0 which defines the time (in seconds) where the audio 
	// will start playing from
	void setTimeOffset(float time);
	float getTimeOffset() const;
	// This function takes a value from 0 to 1 which represents 0 to 100% volume
	void setVolume(float volume);
	// This function gets the instance volume defined by the function setVolume (1 by default).
	// Note however that the final volume heard in-game can have other modifiers like sound 
	// attenuation affecting it
	float getVolume() const;
	// The pitch takes a value between 0 to positive infinity, where 1 is the identity and values 
	// lower and higher the 1 will respectivly lower and higher the pitch. Pitch may also effect the
	// speed of with a sound is played at
	void setPitch(float pitch);
	float getPitch() const;
	// The relative bool specifies if the position for the sound should be relative to the listener
	// or be an absolute position in the world. If relative is true, the relative position to the 
	// listener will still be maintained even if the listener moves
	void setPosition(float3 position, bool relative = false);
	float3 getPosition() const;

	// This function sets how the volume should change based on the distance between the sound and 
	// the listener. Calling this function also enables the sound attenuation effect
	void setSoundAttenuation(AttenuationModel model);
	// This function sets how the volume should change based on the distance between the sound and 
	// the listener. Calling this function also enables the sound attenuation effect
	void setSoundAttenuation(AttenuationFunction function, float rolloff, float offset, bool clamp = false, float maxClamp = 1.0f, float minClamp = 0.0f, float maxClampEnd = 0.0f, float minClampStart = 100.0f);
	// Set true or false for whether or not distance should effect the volume of the sound. Use
	// setSoundAttenuation to specify exactly how the sound should be effected by distance, if
	// no explicit sound attenuation is selected a default one will be used.
	void enableSoundAttenuation(bool enable);
	// Set true or false for whether or not the sound should be effected by the environment
	void enableOcclusion(bool enable);
	void fadeIn(double time);
	void fadeOut(double time);

	bool isPlaying() const;
	bool isLooping() const;
	// Returns true or false based on whether the position of the sound is set relative to the player
	bool isRelative() const;
};

