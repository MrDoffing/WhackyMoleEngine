#pragma once
#include "AttenuationFunctions.h"

typedef int SoundID;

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
	bool relative = true;
	bool effectsEnabled = false;
	bool cullingEnabled = true;
	float cullingThreshold = 0.01f;

	// Sound occlusion
	float minObstructionPitch = 1.0f;
	float minObstructionVolume = 5.0f;

	// Sound attenuation
	AttenuationModel soundAttenuation;
};