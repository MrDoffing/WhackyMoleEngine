#pragma once
#include "SimpleTypes.h"
/* The purpose of this class is to create the random field of values to base object placement with */

class MineralPlacer
{
private:

	//static void takeAverage(vec3D<float>& map);

public:
	static vec3D<float> getRandomMap(int dataSize, int nrOfObjects, float amplitudes[]);
	static vec3D<float> getFiltered(vec3D<float>& low, vec3D<float>& high);
	
	static void drawDebug(vec3D<float>& vec, float3 pos, float3 sizes, float3 color);

};

