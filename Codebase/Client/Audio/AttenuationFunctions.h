#pragma once

/*
*  These attenuation functions define how sound dissipates based on distance. Other then
*  distance the functions takes rolloff which is a number between 0 to 1 that defines 
*  how fast the sound dissipates, 0 being the slowest and 1 being the fastest. Offset is 
*  a variable between 0 to infinity and moves the model forward off shooting it from the 
*  y-axis.
*/

// Attenuation function pointer
typedef float(*atnFuncPtr)(float distance, float rolloff, float offset);

float linearAttenuation(float distance, float rolloff, float offset);
float exponentialAttenuation(float distance, float rolloff, float offset);