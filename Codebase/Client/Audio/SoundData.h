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
	float instanceVolume = 1.0f, volume = 1.0f;
	float instancePitch = 1.0f, pitch = 1.0f;
	bool startPlaying = false, looping = false;
	bool persistent = false, deleteSound = false;

	// Streaming buffers
	bool streamingData = false;
	bool streamActive = false;
	std::shared_ptr<sf::InputSoundFile> fileStream;
	std::vector<ALuint> buffers;

	// Sound obstruction
	float obstruction = 0.0f;

	// Attenuation
	AttenuationModel soundAttenuation;
};