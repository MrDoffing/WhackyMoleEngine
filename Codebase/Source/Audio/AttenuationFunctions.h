#pragma once

/*
*  These attenuation functions define how sound changes based on a variable x and returns 
*  a value between 0 and 1, generaly being volume. Other then the x values these functions 
*  takes two other variables. One defines how fast the function goes from 1 to 0 generaly
*  called rolloff and the second being a offset from y-axis usually called offset.
*/

typedef float(*AttenuationFunction)(float x, float rolloff, float offset);

// Linear function defined as x*k+m.
// Interactive visualization: https://www.desmos.com/calculator/vtr7myl49m
float linearAttenuation(float x, float k, float m);

// Function defined as (1 - rolloff)^(x - offset) where rolloff is between 0 to 1.
// Interactive visualization: https://www.desmos.com/calculator/cjej10wa40
float exponentialAttenuation(float x, float rolloff, float offset);

// Function defined as (1 - rolloff)/(x - offset) where rolloff is between 0 to 1 
// and return 1 if for negative values or if denominator equals 1
// Interactive visualization: https://www.desmos.com/calculator/lsyyx3csfm
float negativeExponentialAttenuation(float x, float rolloff, float offset);

// Function defined as (1-x/offset)^rolloff where rolloff is between 0 to inf+ and offset is between 0 to inf+.
// Function returns 0 if x is greater than offset.
// Interactive visualization: https://www.desmos.com/calculator/xjplotcnvq
float customNegativeExponentialAttenuation(float x, float rolloff, float offset);

struct AttenuationModel
{
	AttenuationFunction function = exponentialAttenuation;
	float rolloff = 0.4f, offset = 0.0f;
	bool clamp = true;
	float clampMax = 1.0f, clampMaxEnd = 0.0f, clampMin = 0.0f, clampMinStart = 8.0f;

	float calc(float x) {
		float y = function(x, rolloff, offset);
		if (clamp)
		{
			if (x <= clampMaxEnd)
				y = clampMax;
			else if (x >= clampMinStart)
				y = clampMin;
		}
		return y;
	}
};