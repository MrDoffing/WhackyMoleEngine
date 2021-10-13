#pragma once
#include "MarchingCubeHandler.h"
/* The purpose of this class is to create the random field of values to base object placement with */

class MineralPlacer
{
private:
	vec3D<float> m_randomMap;
	int3 m_dataSizes;
	int m_nrOfObjects;
public:
	vec3D<float> getRandomMap(int3 dataSizes, int nrOfObjects);
};

