#pragma once
#include "AttenuationFunctions.h"

typedef size_t SoundID;

enum SoundType
{
	Music,
	Effect
};

struct SoundData
{
	// General
	SoundID id = 0;
	ALuint source = 0;
	SoundType type = SoundType::Effect;
	float instanceVolume = 1.0f, volume = 1.0f;
	float instancePitch = 1.0f, pitch = 1.0f;
	bool startPlaying = false, looping = false;
	bool connectedToSound = false;

	// Streaming buffers
	bool streamingData = false;
	bool streamActive = false;
	sf::InputSoundFile fileStream;
	std::vector<ALuint> buffers;

	// Sound occlusion
	bool occluionActive = false;
	float obstruction = 0.0f;

	// Sound attenuation
	bool soundAttenuationActive = false;
	AttenuationModel soundAttenuation;
};