#include "pch.h"
#include "AttenuationFunctions.h"

float linearAttenuation(float distance, float rolloff, float offset)
{
	distance = abs(distance);
	rolloff = -Map(rolloff, 0.0f, 1.0f, 0.0f, 10.0f);
	offset = abs(offset);

	return distance * rolloff + offset;
}

float exponentialAttenuation(float distance, float rolloff, float offset)
{
	distance = abs(distance);
	rolloff = 1.0f - Clamp<float>(rolloff, 0.0f, 1.0f);
	offset = abs(offset);

	return powf(rolloff, distance - offset);
}
