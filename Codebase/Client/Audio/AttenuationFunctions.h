#pragma once

/*
*  These attenuation functions define how sound dissipates based on distance and returns 
*  a value between 0 and 1 and (0-100% volume). Other then distance the functions takes 
*  rolloff which is a number between 0 to 1 that defines how fast the sound dissipates, 
*  0 being the slowest and 1 being the fastest. Offset is a variable between 0 to 
*  infinity and moves the model forward off shooting it from the y-axis.
*/

/* Attenuation function pointer
*  Input: distance [0, inf), rolloff  [0, 1], offset   [0, inf)
*/
typedef float(*AttenuationFunction)(float distance, float rolloff, float offset);

float linearAttenuation(float distance, float rolloff, float offset);
float exponentialAttenuation(float distance, float rolloff, float offset);
float reciprocalExponentialAttenuation(float distance, float rolloff, float offset);

struct AttenuationModel
{
	AttenuationFunction attenuationFunction = linearAttenuation;
	float rolloff = 0.0f, offset = 1.0f;
	bool clamp = false;
	float clampMax = 1.0f, clampMaxEnd = 0.0f, clampMin = 0.0f, clampMinStart = 10.0f;
};