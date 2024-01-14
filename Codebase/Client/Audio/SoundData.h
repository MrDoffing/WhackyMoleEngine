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
	std::string sound;
	SoundType type = SoundType::Effect;
	float3 position;
	float volume = 1.0f;
	float pitch = 1.0f;
	bool looping = false;
	bool relative = false;
	bool effectsEnabled = false;

	// Sound occlusion
	float minObstructionPitch = 1.0f;
	float minObstructionVolume = 5.0f;

	// Sound attenuation
	AttenuationModel soundAttenuation;
};