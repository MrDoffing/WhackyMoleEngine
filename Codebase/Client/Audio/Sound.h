#pragma once
#include "SoundData.h"

class Sound
{
private:
	std::shared_ptr<SoundData> data;

public:
	Sound(std::shared_ptr<SoundData> data);
	~Sound();

	void play(bool loop = false);
	void pause();

	void setTimeOffset(double time);
	double getTimeOffset() const;
	void setVolume(float volume);
	float getVolume() const;
	void setPitch(float pitch);
	float getPitch() const;
	void setPosition(float3 position, bool relative = false);
	float3 getPosition() const;

	void setSoundAttenuation(AttenuationModel model);
	void setSoundAttenuation(AttenuationFunction function, float rolloff, float offset, bool clamp, float maxClamp, float minClamp, float maxClampEnd, float minClampStart);

	bool isPlaying() const;
	bool isLooping() const;
	bool isRelative() const;
};

