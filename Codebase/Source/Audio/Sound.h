#pragma once
#include "SoundData.h"
#include "AudioController.h"

class Sound
{
private:
	AudioController* m_ac;

	SoundData m_data;
	std::shared_ptr<SoundID> m_id;

	void createSound();
	void initialize();

public:
	Sound(std::string sound, SoundType type = SoundType::Effect);
	Sound();
	~Sound();

	void setSound(std::string sound, SoundType type = SoundType::Effect);

	void play(bool loop = false);
	// Will pause the sound and can be resumed at current time by using play. Idealy use
	// the stop function if resume playing at current time is not relavent.
	void pause();
	// Will stop the sound from playing, remove the sound instance, and rewind time offset 
	// back to zero.
	void stop();

	// Will fade in the volume of the sound over a specified time. The sounds needs to be
	// playing or paused for the fade in to take effect.
	void fadeIn(double time);
	// Will fade out the volume of the sound over a specified time. The sounds needs to be
	// playing or paused for the fade out to take effect.
	void fadeOut(double time);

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
	// the listener. Calling this function also enables sound effects
	void setAttenuation(const AttenuationModel& model);
	// This function sets how the volume should change based on the distance between the sound and 
	// the listener. Calling this function also enables sound effects
	void setSoundAttenuation(AttenuationFunction function, float rolloff, float offset, bool clamp = false, float maxClamp = 1.0f, float minClamp = 0.0f, float maxClampEnd = 0.0f, float minClampStart = 100.0f);
	// Sets how low the volume and pitch can go if the sound is obstructed. Calling this function 
	// also enables sound effects
	void setOcclusionMuffle(float minVolume, float minPitch);
	// Set true or false if the sound should be effected by sound attenuation 
	// and the environment (reverb/occlusion)
	void setEffects(bool enable);
	// Set true or false if the sound should be culled away when going below certain volume 
	// threshold. This threshold is set with function setCullingThreshold.
	void setCulling(bool enable);
	bool isCullingEnabled() const;
	// Sets a volume threshold (between 0 to 1) for modefiers like sound attenuation and occlusion which if a sound 
	// goes below gets culled.
	void setCullingThreshold(float threshold);
	float getCullingThreshold() const;

	bool isPlaying() const;
	bool isLooping() const;
	// Returns true or false based on whether the position of the sound is set relative to the player
	bool isRelative() const;
	bool isEffectsEnabled() const;
};

