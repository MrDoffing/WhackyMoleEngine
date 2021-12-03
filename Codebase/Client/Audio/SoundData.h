#pragma once
#include "AttenuationFunctions.h"
#include "Updatable.h"

typedef size_t SoundID;

enum SoundType
{
	Music,
	Effect
};

struct SoundData
{
	Updatable* soundUpdate;

	// General
	SoundID id = 0;
	ALuint source = 0;
	SoundType type = SoundType::Effect;
	float instanceVolume = 1.0f;
	float instancePitch = 1.0f;
	bool startPlaying = false, looping = false;
	bool connectedToSound = false;

	// Streaming buffers
	bool streamingData = false;
	bool streamActive = false;
	sf::InputSoundFile fileStream;
	std::vector<ALuint> buffers;

	// Sound obstruction
	float obstruction = 0.0f;

	// Attenuation
	AttenuationModel soundAttenuation;
};