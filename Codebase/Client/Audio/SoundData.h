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
	bool persistent = false;

	// Streaming buffers
	bool streamActive = false;
	std::shared_ptr<sf::InputSoundFile> fileStream;
	std::vector<ALuint> buffers;
	bool looping = false;

	// Sound obstruction
	float obstruction = 0.0f;

	// Attenuation
	AttenuationModel soundAttenuation;
};