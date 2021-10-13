#include "pch.h"
#include "MineralPlacer.h"



vec3D<float> MineralPlacer::getRandomMap(int3 dataSizes, int nrOfObjects)
{
	vec3D<float> map = makeVec3D<float>(dataSizes, 0);
	
	for (size_t z = 0; z < dataSizes.z; z++)
	{
		for (size_t y = 0; y < dataSizes.y; y++)
		{
			for (size_t x = 0; x < dataSizes.x; x++)
			{
				map[x][y][z] = RandomFloat(0, 1);
			}
		}
	}

	


	return map;
}
