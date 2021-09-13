#include "MarchingCube.h"

void MarchingCube::initDataTexture(int sizeX, int sizeY, int sizeZ)
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_terrainData = std::make_unique<float[]>(m_sizeX * m_sizeY * m_sizeZ);
}

void MarchingCube::setTerrainPixel(int x, int y, int z, float value)
{
	m_terrainData[x + y * m_sizeX + z * m_sizeX * m_sizeY] = value;
}

float MarchingCube::getTerrainPixel(int x, int y, int z) const
{
	return m_terrainData[x + y * m_sizeX + z * m_sizeX * m_sizeY];
}

MarchingCube::MarchingCube()
{
}

MarchingCube::~MarchingCube()
{
}

/* Simple placeholder data generation function.
	Creates a sphere. */
void MarchingCube::generateData_placeholderVersion(int sizeX, int sizeY, int sizeZ)
{
	initDataTexture(sizeX, sizeY, sizeZ);

	float boundSize = 100;
	float planetRadius = 40;
	float3 id;
	float3 dataSizeMinusOne((float)sizeX - 1, (float)sizeY - 1, (float)sizeZ - 1);

	for (int iz = 0; iz < sizeZ; iz++)
	{
		id.z = (float)iz;
		for (int iy = 0; iy < sizeY; iy++)
		{
			id.y = (float)iy;
			for (int ix = 0; ix < sizeX; ix++)
			{
				id.x = (float)ix;
				float3 worldPos = (id / (dataSizeMinusOne)) * boundSize;
				float distFromCentre = worldPos.Length();
				float mapValue = distFromCentre - planetRadius;

				setTerrainPixel(ix, iy, iz, mapValue);
			}
		}
	}
}
