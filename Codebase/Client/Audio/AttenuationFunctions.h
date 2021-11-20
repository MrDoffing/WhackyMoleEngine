#pragma once

typedef float(*atnFuncPtr)(float distance, float rolloff, float offset);

float linearAttenuation(float distance, float rolloff, float offset);
float exponentialAttenuation(float distance, float rolloff, float offset);