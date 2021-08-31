#pragma once
#include <random>
//#include <math.h>

/* Generate a random float between low to high */
static float RandomFloat(float low = 0.f, float high = 1.f) {
	float randomCoefficent = (float)(rand() % RAND_MAX) / (float)RAND_MAX; // normalize
	return low + randomCoefficent * (high - low);
}

/* Map value from interval [low, high] to new value corresponding to interval [newLow, newHigh] */
static float Map(float value, float low, float high, float newLow, float newHigh) {
	float oldCoefficient = (value / (low + (high - low)));
	float newRange = (newHigh - newLow) + newLow;
	return oldCoefficient * newRange;
}

/* Binds value to not go beyond min and max values */
template <typename TYPE> static TYPE Clamp(TYPE v, TYPE v_min, TYPE v_max) {
	return (v > max ? max : (v < min ? min : v));
}

/* Lerp between two values. Parameters require addition and multiplication operators! */
template <typename VARTYPE> static VARTYPE lerp(VARTYPE t1, VARTYPE t2, float mix) {
	return t1 * (1 - mix) + t2 * mix;
}

/* Modulus operation that also affects negative values */
static float mod(float v, float mod) {
	v = fmod(v, mod);
	if (v < 0)
		v = mod + v;
	return v;
}
static int mod(int v, int mod) {
	v = v % mod;
	if (v < 0)
		v = mod + v;
	return v;
}