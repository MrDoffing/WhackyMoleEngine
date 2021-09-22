#include "pch.h"
#include "MarchingCubeHandler.h"
#include <Profiler.h>
#include <ThreadPool\ThreadPool.h>

void MarchingCubeHandler::initDataTexture(int sizeX, int sizeY, int sizeZ)
{
	// Round down to multiple of the amount of MarchingCubes. Don't want to handle exception cases at ends right now
	m_sizeX = sizeX - (sizeX % s_nrCubes);
	m_sizeY = sizeY - (sizeY % s_nrCubes);
	m_sizeZ = sizeZ - (sizeZ % s_nrCubes);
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
	float4x4 invWorldMat = getMatrix().Invert();

	// worldSpace [-inf, inf] to localSpace [0, 1]
	float3::Transform(pos, invWorldMat);

	// localSpace to dataSpace [0, m_sizeX/Y/Z]
	float3 dataSizes((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);
	pos *= dataSizes;
	return pos;
}

void MarchingCubeHandler::_draw(const float4x4& matrix)
{
	// todo: needs culling

	for (int z = 0; z < s_nrCubes; z++)
	{
		for (int y = 0; y < s_nrCubes; y++)
		{
			for (int x = 0; x < s_nrCubes; x++)
			{
				m_mcs[x][y][z].draw(matrix);
			}
		}
	}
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

void MarchingCubeHandler::initCubes()
{
	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);
	int3 startDataPos;

	float3 worldStride(float3(1, 1, 1) / s_nrCubes);

	// set static members
	MarchingCube::setNrCubes(s_nrCubes);
	MarchingCube::setTerrainData(m_terrainData);

	// init cubes
	for (int z = 0; z < s_nrCubes; z++)
	{
		startDataPos.z = z * dataStride.z;
		for (int y = 0; y < s_nrCubes; y++)
		{
			startDataPos.y = y * dataStride.y;
			for (int x = 0; x < s_nrCubes; x++)
			{
				startDataPos.x = x * dataStride.x;

				m_mcs[x][y][z].setStartDataPos(startDataPos);
				m_mcs[x][y][z].move(float3((float)x, (float)y, (float)z) * worldStride);
				m_mcs[x][y][z].setScale(worldStride);
				m_mcs[x][y][z].setDataSizes(dataStride);
			}
		}
	}
}

// todo: figure out multithreading.
// todo: GPU alternative
void MarchingCubeHandler::runAllMarchingCubes()
{
	Profiler::start("RunAllMarchingCubes_thread_1_loop");
	ThreadPool* tp = ThreadPool::getInstance();
	for (int z = 0; z < s_nrCubes; z++)
	{
		tp->queue([this, z] {
			for (int y = 0; y < s_nrCubes; y++)
			{
				for (int x = 0; x < s_nrCubes; x++)
				{
					m_mcs[x][y][z].runMarchingCubes();
				}
			}
			});
	}
	tp->WaitForAll();
	m_marchingCubeQueue.clear();
	Profiler::stop();

	//Profiler::start("RunAllMarchingCubes_thread_2_loop");
	//
	//for (int z = 0; z < s_nrCubes; z++)
	//{
	//	for (int y = 0; y < s_nrCubes; y++)
	//	{
	//		tp->queue([this, y, z] {
	//			for (int x = 0; x < s_nrCubes; x++)
	//			{
	//				m_mcs[x][y][z].runMarchingCubes();
	//			}
	//			});
	//	}
	//}
	//m_marchingCubeQueue.clear();
	//tp->WaitForAll();
	//Profiler::stop();
	//
	//Profiler::start("RunAllMarchingCubes_thread_3_loop");
	//for (int z = 0; z < s_nrCubes; z++)
	//{
	//	for (int y = 0; y < s_nrCubes; y++)
	//	{
	//		for (int x = 0; x < s_nrCubes; x++)
	//		{
	//			tp->queue([this, x, y, z] {
	//				m_mcs[x][y][z].runMarchingCubes();
	//				});
	//		}
	//	}
	//}
	//m_marchingCubeQueue.clear();
	//tp->WaitForAll();
	//Profiler::stop();
}

void MarchingCubeHandler::runQueuedMarchingCubes()
{
	Profiler::start("RunQueuedMarchingCubes");

	ThreadPool* tp = ThreadPool::getInstance();
	std::cout << "queue length: " << m_marchingCubeQueue.size() << std::endl;
	while (!m_marchingCubeQueue.empty())
	{
		int3 id = m_marchingCubeQueue.back();
		m_marchingCubeQueue.pop_back();
		tp->queue([this, id] {
			m_mcs[id.x][id.y][id.z].runMarchingCubes();
			std::cout << "done" << std::endl;
			});
	}

	tp->WaitForAll();
	Profiler::stop();
}

// Old singlethread variants
void MarchingCubeHandler::runAllMarchingCubesSingleThread()
{
	Profiler::start("RunAllMarchingCubes_Single");
	ThreadPool* tp = ThreadPool::getInstance();
	for (int z = 0; z < s_nrCubes; z++)
	{
		tp->queue([this, z] {
			for (int y = 0; y < s_nrCubes; y++)
			{
				for (int x = 0; x < s_nrCubes; x++)
				{
					m_mcs[x][y][z].runMarchingCubes();
				}
			}
			});
	}
	m_marchingCubeQueue.clear();
	tp->WaitForAll();
	Profiler::stop();

}
void MarchingCubeHandler::runQueuedMarchingCubesSingleThread()
{
	Profiler::start("RunAllMarchingCubes_Single");
	while (!m_marchingCubeQueue.empty())
	{
		int3 id = m_marchingCubeQueue.back();
		m_marchingCubeQueue.pop_back();

		m_mcs[id.x][id.y][id.z].runMarchingCubes();
	}
	Profiler::stop();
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
	initDataTexture(sizeX, sizeY, sizeZ);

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
	initDataTexture(sizeX, sizeY, sizeZ);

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
		destroySphere(float3(x, y, z), strength);
	}

	//m_dataHasChanged = true;
}

void MarchingCubeHandler::destroySphere(float3 pos, float radius)
{
	pos = translateWorldToDataSpace(pos);
	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);

	//raise destruction
	for (int iz = (int)max(0, roundf(pos.z - radius)); iz < (int)min(roundf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, roundf(pos.y - radius)); iy < (int)min(roundf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, roundf(pos.x - radius)); ix < (int)min(roundf(pos.x + radius), m_sizeX - 1); ix++)
			{
				if ((pos - float3((float)ix, (float)iy, (float)iz)).Length() < radius)
				{
					setTerrainPixel(ix, iy, iz, m_destroyValue);

					// Find which marching cubes are affected and add them to the update queue if id isn't aleady there.
					// This find will run unnecessarely often. Should look into alternative methods
					int3 id = int3(ix / dataStride.x, iy / dataStride.y, iz / dataStride.z);
					if (std::find(m_marchingCubeQueue.begin(), m_marchingCubeQueue.end(), id) == m_marchingCubeQueue.end())
						m_marchingCubeQueue.push_back(id);
				}
			}
		}
	}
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
