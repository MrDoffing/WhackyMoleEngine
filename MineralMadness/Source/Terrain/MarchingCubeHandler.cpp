#include "pch.h"
#include "MarchingCubeHandler.h"

void MarchingCubeHandler::initDataTexture(int sizeX, int sizeY, int sizeZ)
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;

	std::shared_ptr<float[]> sp(new float[m_totalSize]);
	m_terrainData.swap(sp);
}

void MarchingCubeHandler::setTerrainPixel(int x, int y, int z, float value)
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize)
		m_terrainData[index] = value;
}

float MarchingCubeHandler::getTerrainPixel(int x, int y, int z) const
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize)
		return m_terrainData[index];
	else
		return 100;
}

float3 MarchingCubeHandler::translateWorldToDataSpace(float3 pos)
{
	// translate worldPos to terrainData's local position. (Assumes terrain is not rotated)	
	float4x4 invWorldMat = float4x4::CreateScale(m_scale).Invert();

	// worldSpace [-inf, inf] to localSpace [0, 1]
	float3::Transform(pos, invWorldMat);

	// localSpace to dataSpace [0, m_sizeX/Y/Z]
	float3 dataSizes((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);
	pos *= dataSizes;
	return pos;
}

MarchingCubeHandler::MarchingCubeHandler()
{
	m_sizeX = 0;
	m_sizeY = 0;
	m_sizeZ = 0;
	m_totalSize = 0;

	m_surfaceValue = 0.f;
	m_destroyValue = 10.f;
}

MarchingCubeHandler::~MarchingCubeHandler()
{
}

void MarchingCubeHandler::initCubes(float3 scale)
{
	m_scale = scale;
	float3 cubeScale = m_scale / s_nrCubes;

	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);
	int3 startDataPos;

	float3 worldStride(m_scale / s_nrCubes);

	// set static members
	MarchingCube::setNrCubes(s_nrCubes);
	MarchingCube::setTerrainData(m_terrainData);

	// init cubes
	for (int z = 0; z < s_nrCubes/2; z++)
	{
		startDataPos.z = z * dataStride.z;
		for (int y = 0; y < s_nrCubes; y++)
		{
			startDataPos.y = y * dataStride.y;
			for (int x = 0; x < s_nrCubes; x++)
			{
				startDataPos.x = x * dataStride.x;
				
				m_mcs[x][y][z].setStartDataPos(startDataPos);
				m_mcs[x][y][z].move(float3(x, y, z) * worldStride);
				m_mcs[x][y][z].setScale(cubeScale);		
				m_mcs[x][y][z].setDataSizes(dataStride);
			}
		}
	}
}

void MarchingCubeHandler::draw()
{
	// todo: needs culling

	for (int z = 0; z < s_nrCubes; z++)
	{
		for (int y = 0; y < s_nrCubes; y++)
		{
			for (int x = 0; x < s_nrCubes; x++)
			{
				m_mcs[x][y][z].draw();
			}
		}
	}
}

void MarchingCubeHandler::runAllMarchingCubes()
{
	// todo: needs alternatives later that only run those that need update.
	// idea: when destroying data, figure out which cubes updated, then save an index into a vector
	for (int z = 0; z < s_nrCubes; z++)
	{
		for (int y = 0; y < s_nrCubes; y++)
		{
			for (int x = 0; x < s_nrCubes; x++)
			{
				m_mcs[x][y][z].runMarchingCubes();
			}
		}
	}
}

void MarchingCubeHandler::setTerrainData(int sizeX, int sizeY, int sizeZ, float arr[])
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;

	std::shared_ptr<float[]> sp(arr);
	m_terrainData.swap(sp);
}

void MarchingCubeHandler::setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<float[]> sp)
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;
	m_terrainData = sp;
}

void MarchingCubeHandler::generateData_sphere(int sizeX, int sizeY, int sizeZ)
{
	initDataTexture(sizeX * s_nrCubes, sizeY * s_nrCubes, sizeZ * s_nrCubes);

	float boundSize = 10;
	float planetRadius = 4;
	float3 id;
	float3 dataSizeMinusOne((float)m_sizeX - 1, (float)m_sizeY - 1, (float)m_sizeZ - 1);

	for (int iz = 0; iz < m_sizeZ; iz++)
	{
		id.z = (float)iz;
		for (int iy = 0; iy < m_sizeY; iy++)
		{
			id.y = (float)iy;
			for (int ix = 0; ix < m_sizeX; ix++)
			{
				id.x = (float)ix;

				// Sphere
				float3 worldPos = ((id / dataSizeMinusOne) - float3(0.5, 0.5, 0.5)) * boundSize;
				float distFromCentre = worldPos.Length();
				float mapValue = distFromCentre - planetRadius;
				setTerrainPixel(ix, iy, iz, mapValue);

			}
		}
	}
	//m_dataHasChanged = true;
}

void MarchingCubeHandler::generateData_cheese(int sizeX, int sizeY, int sizeZ)
{
	initDataTexture(sizeX*s_nrCubes, sizeY*s_nrCubes, sizeZ*s_nrCubes);

	for (float iz = 0; iz < m_sizeZ; iz++)
	{
		for (float iy = 0; iy < m_sizeY; iy++)
		{
			for (float ix = 0; ix < m_sizeX; ix++)
			{
				float radius = (m_sizeX + m_sizeZ) / 2.f;
				float angle = 3 / 3.5f;
				float2 pos(ix, iz);
				float2 posNorm(pos);
				posNorm.Normalize();
				float2 one(1, 1);
				one.Normalize();

				if (pos.Length() < radius && posNorm.Dot(one) > angle)
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), -10);
				else
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), 10);

				if (iy == 0 || (m_sizeY * 0.6) < iy)
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), 10);
			}
		}
	}

	//Create cheese holes
	for (size_t i = 0; i < 100; i++)
	{
		float x = RandomFloat(0.0f, 1.0f);
		float y = RandomFloat(0.0f, 1.0f);
		float z = RandomFloat(0.0f, 1.0f);
		float strength = RandomFloat(m_sizeX * 0.01f, m_sizeX * 0.07f);;
		destroySphere(float3(x, y, z), strength, false);
	}

	//m_dataHasChanged = true;
}

void MarchingCubeHandler::destroySphere(float3 pos, float radius, bool updateMesh)
{
	pos = translateWorldToDataSpace(pos);

	//raise destruction
	for (int iz = (int)max(0, roundf(pos.z - radius)); iz < (int)min(roundf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, roundf(pos.y - radius)); iy < (int)min(roundf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, roundf(pos.x - radius)); ix < (int)min(roundf(pos.x + radius), m_sizeX - 1); ix++)
			{
				//if (pos.x - ix < radius3.x && pos.y - iy < radius3.y && pos.z - iz < radius3.z)
				if ((pos - float3((float)ix, (float)iy, (float)iz)).Length() < radius)
				{
					setTerrainPixel(ix, iy, iz, m_destroyValue);
				}
			}
		}
	}

	//m_dataHasChanged = true;

	// update terrain
	//if (updateMesh)
	//	runMarchingCubes();
}

float MarchingCubeHandler::getTerrainValue(float3 worldPos)
{
	float3 pos = translateWorldToDataSpace(worldPos);
	return getTerrainPixel((int)pos.x, (int)pos.y, (int)pos.z);
}

bool MarchingCubeHandler::isInGround(float3 worldPos)
{
	return getTerrainValue(worldPos) < m_surfaceValue;
}
