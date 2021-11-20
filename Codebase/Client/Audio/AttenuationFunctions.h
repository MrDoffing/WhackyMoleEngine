#pragma once

typedef float(*atnFuncPtr)(float, float, float);

float linearAttenuation(float distance, float rolloff, float offset);
float exponentialAttenuation(float distance, float rolloff, float offset);