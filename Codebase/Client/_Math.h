#pragma once
#include <random>

/* Generate a random float between low to high */
static float RandomFloat(float low = 0.f, float high = 1.f) 
{
	float randomCoefficent = (float)(rand() % RAND_MAX) / (float)RAND_MAX; // normalize
	return low + randomCoefficent * (high - low);
}

/* Map value from interval [low, high] to new value corresponding to interval [newLow, newHigh] */
static float Map(float value, float low, float high, float newLow, float newHigh) 
{
	float oldCoefficient = (value / (low + (high - low)));
	float newRange = (newHigh - newLow) + newLow;
	return oldCoefficient * newRange;
}

/* Binds value to not go beyond min and max values */
template <typename TYPE> static TYPE Clamp(TYPE v, TYPE v_min, TYPE v_max) 
{
	return (v > v_max ? v_max : (v < v_min ? v_min : v));
}

/* Lerp between two values. Parameters require addition and multiplication operators! */
template <typename VARTYPE> static VARTYPE Lerp(VARTYPE t1, VARTYPE t2, float mix) 
{
	return t1 * (1 - mix) + t2 * mix;
}

/* Modulus operation that also affects negative values */
static float Mod(float v, float mod) 
{
	v = fmod(v, mod);
	if (v < 0)
		v = mod + v;
	return v;
}
static int Mod(int v, int mod) 
{
	v = v % mod;
	if (v < 0)
		v = mod + v;
	return v;
}

// Taken from: https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles
static float3 ToEulerAngles(float4 q) {
    float3 angles;

    // roll (x-axis rotation)
    double sinr_cosp = 2 * (q.w * q.x + q.y * q.z);
    double cosr_cosp = 1 - 2 * (q.x * q.x + q.y * q.y);
    angles.x = std::atan2(sinr_cosp, cosr_cosp);

    // pitch (y-axis rotation)
    double sinp = 2 * (q.w * q.y - q.z * q.x);
    if (std::abs(sinp) >= 1)
        angles.y = std::copysign(M_PI / 2, sinp); // use 90 degrees if out of range
    else
        angles.y = std::asin(sinp);

    // yaw (z-axis rotation)
    double siny_cosp = 2 * (q.w * q.z + q.x * q.y);
    double cosy_cosp = 1 - 2 * (q.y * q.y + q.z * q.z);
    angles.z = std::atan2(siny_cosp, cosy_cosp);

    return angles;
}

// Taken from: https://en.wikipedia.org/wiki/Conversion_between_quaternions_and_Euler_angles
static float4 ToQuaternion(float3 euler) // yaw (Z), pitch (Y), roll (X)
{
    // Abbreviations for the various angular functions
    double cy = cos(euler.z * 0.5); // yaw
    double sy = sin(euler.z * 0.5); // yaw
    double cp = cos(euler.y * 0.5); // pitch
    double sp = sin(euler.y * 0.5); // pitch
    double cr = cos(euler.x * 0.5); // roll
    double sr = sin(euler.x * 0.5); // roll

    float4 q;
    q.w = cr * cp * cy + sr * sp * sy;
    q.x = sr * cp * cy - cr * sp * sy;
    q.y = cr * sp * cy + sr * cp * sy;
    q.z = cr * cp * sy - sr * sp * cy;

    return q;
}