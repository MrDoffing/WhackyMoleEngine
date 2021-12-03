#pragma once
#include "SoundData.h"
#include "MarchingCubeHandler.h"

class Sound : public Updatable
{
private:
	std::weak_ptr<SoundData> m_data;
	std::shared_ptr<MarchingCubeHandler> m_terrain;

	void resetValues();
	void updateSoundAttenuation();
	void updateObstruction();
public:
	//Sound(std::weak_ptr<SoundData> soundData);
	Sound(std::string sound, SoundType type = SoundType::Effect, bool streamAudio = false);
	Sound();
	~Sound();

	void createSound(std::string sound, SoundType type = SoundType::Effect, bool streamAudio = false);
	//void setSoundData(std::weak_ptr<SoundData> soundData);

	/* No need to use this function, update is called from the AudioController */
	void update(double dt) override;

	void play(bool loop = false);
	void pause();

	/* This function sets an offset from 0 which defines the time (in seconds) where the audio 
	will start playing from */
	void setTimeOffset(float time);
	float getTimeOffset() const;
	/* This function takes a value from 0 to 1 which represents 0 to 100% volume */
	void setVolume(float volume);
	/* This function gets the instance volume defined by the function setVolume (1 by default).
	Note however that the final volume heard in-game can have other modifiers like sound 
	attenuation affecting it */
	float getVolume() const;
	/* The pitch takes a value between 0 to positive infinity, where 1 is the identity and values 
	lower and higher the 1 will respectivly lower and higher the pitch. Pitch may also effect the
	speed of with a sound is played at */
	void setPitch(float pitch);
	float getPitch() const;
	/* The relative bool specifies if the position for the sound should be relative to the listener
	or be an absolute position in the world. If relative is true, the relative position to the 
	listener will still be maintained even if the listener moves */
	void setPosition(float3 position, bool relative = false);
	float3 getPosition() const;

	/* This function sets the sound attenuation. AttenuationModel holds a function pointer
	pointing to a function that will be used to calculate the attenuation. The attenuation function
	takes two values; rolloff and offset which define how fast the sound dissipates and some offset
	from the y-axis. */
	void setSoundAttenuation(AttenuationModel model);
	void setSoundAttenuation(AttenuationFunction function, float rolloff, float offset, bool clamp, float maxClamp, float minClamp, float maxClampEnd, float minClampStart);
	/* Send in a pointer to MarchingCubeHandler to enable the sound to take the envierment
	into account */
	void setTerrain(std::shared_ptr<MarchingCubeHandler> terrain);

	bool isPlaying() const;
	bool isLooping() const;
	/* Returns true or false based on whether the position of the sound is set relative to the player */
	bool isRelative() const;
};

