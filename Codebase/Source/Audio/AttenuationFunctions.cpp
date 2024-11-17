#include "pch.h"
#include "AttenuationFunctions.h"

float linearAttenuation(float x, float k, float m)
{
	float y = x * k + m;
	return Clamp<float>(y, 0.0f, 1.0f);
}

float exponentialAttenuation(float x, float rolloff, float offset)
{
	rolloff = Clamp<float>(rolloff, 0.0f, 1.0f);
	return Clamp<float>(powf(1.0f - rolloff, x - offset), 0.0f, 1.0f);
}

float negativeExponentialAttenuation(float x, float rolloff, float offset)
{
	float y = 1.0f;

	if (x != offset)
	{
		rolloff = Clamp<float>(rolloff, 0.0f, 1.0f);
		y = (1.0f - rolloff) / (x - offset);

		if (y < 0)
			y = 1.0f;
		else
			y = Clamp<float>(y, 0.0f, 1.0f);
	}

	return y;
}

float customNegativeExponentialAttenuation(float x, float rolloff, float offset)
{
	if (x >= offset)
		return 0;

	float y = pow(1 - x / offset, rolloff);
	y = Clamp<float>(y, 0, 1);
	return y;
}
