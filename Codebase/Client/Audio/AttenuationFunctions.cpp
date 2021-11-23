#include "pch.h"
#include "AttenuationFunctions.h"

float linearAttenuation(float distance, float rolloff, float offset)
{
	distance = abs(distance);
	rolloff = -Map(rolloff, 0.0f, 1.0f, 0.0f, 10.0f);
	offset = abs(offset);

	return Clamp<float>(distance * rolloff + offset, 0.0f, 1.0f);
}

float exponentialAttenuation(float distance, float rolloff, float offset)
{
	distance = abs(distance);
	rolloff = 1.0f - Clamp<float>(rolloff, 0.0f, 1.0f);
	offset = abs(offset);

	return Clamp<float>(powf(rolloff, distance - offset), 0.0f, 1.0f);
}

float reciprocalExponentialAttenuation(float distance, float rolloff, float offset)
{
	distance = abs(distance);
	rolloff = 1.0f - Map(rolloff, 0.0f, 1.0f, 0.0f, 0.99f);
	offset = abs(offset);

	float attenuation = rolloff / (distance - offset);

	if (attenuation < 0)
		attenuation = 1.0f;
	else
		attenuation = Clamp<float>(attenuation, 0.0f, 1.0f);

	return attenuation;
}
