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
	AttenuationFunction attenuationModel = linearAttenuation;
	float rolloff = 0.0f, offset = 1.0f;
	bool clamp = false;
	float clampMax = 1.0f, clampMaxEnd = 0.0f, clampMin = 0.0f, clampMinStart = 10.0f;
};