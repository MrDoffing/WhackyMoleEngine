#include "pch.h"
#include "MarchingCube.h"
#include "MarchingCubeData.h"
#include <Graphics.h>

void MarchingCube::initDataTexture(int sizeX, int sizeY, int sizeZ)
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;
	m_terrainData = std::make_unique<float[]>(m_totalSize);
}

void MarchingCube::setTerrainPixel(int x, int y, int z, float value)
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize)
		m_terrainData[index] = value;

}

float MarchingCube::getTerrainPixel(int x, int y, int z) const
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize)
		return m_terrainData[index];
	else
		return 100;
}

void MarchingCube::singleMarchCube(int x, int y, int z)
{
	float4 cubeCorners[8];	// corner with position in xyz and density value in w.
	float tx, ty, tz;			// temp position coordinates

	for (size_t i = 0; i < 8; i++)
	{
		tx = (int)roundf((x + MarchingCubeData::vertexOffset[i][0]) * m_cubeLength);
		ty = (int)roundf((y + MarchingCubeData::vertexOffset[i][1]) * m_cubeLength);
		tz = (int)roundf((z + MarchingCubeData::vertexOffset[i][2]) * m_cubeLength);
		float value = getTerrainPixel(tx, ty, tz);
		cubeCorners[i] = Vector4(tx, ty, tz, value);
	}

	// create index flag that identifies which corners are "inside" the surface
	int cubeIndex = 0;
	if (cubeCorners[0].w < m_surfaceValue) { cubeIndex |= 1 << 0; }
	if (cubeCorners[1].w < m_surfaceValue) { cubeIndex |= 1 << 1; }
	if (cubeCorners[2].w < m_surfaceValue) { cubeIndex |= 1 << 2; }
	if (cubeCorners[3].w < m_surfaceValue) { cubeIndex |= 1 << 3; }
	if (cubeCorners[4].w < m_surfaceValue) { cubeIndex |= 1 << 4; }
	if (cubeCorners[5].w < m_surfaceValue) { cubeIndex |= 1 << 5; }
	if (cubeCorners[6].w < m_surfaceValue) { cubeIndex |= 1 << 6; }
	if (cubeCorners[7].w < m_surfaceValue) { cubeIndex |= 1 << 7; }

	// Create the triangels. 
	// triangleConnectionTable holds which edge points should be connected 
	// to create triangles, index is -1 if there is no more triangles in cube. 
	for (size_t i = 0; MarchingCubeData::triangleConnectionTable[cubeIndex][i] != -1; i += 3)
	{
		// Find 
		int edgeIndex = MarchingCubeData::triangleConnectionTable[cubeIndex][i];
		int a0 = MarchingCubeData::edgeConnection[edgeIndex][0];
		int b0 = MarchingCubeData::edgeConnection[edgeIndex][1];

		edgeIndex = MarchingCubeData::triangleConnectionTable[cubeIndex][i + 1];
		int a1 = MarchingCubeData::edgeConnection[edgeIndex][0];
		int b1 = MarchingCubeData::edgeConnection[edgeIndex][1];

		edgeIndex = MarchingCubeData::triangleConnectionTable[cubeIndex][i + 2];
		int a2 = MarchingCubeData::edgeConnection[edgeIndex][0];
		int b2 = MarchingCubeData::edgeConnection[edgeIndex][1];

		float3 tri[3];
		tri[0] = MarchingCubeData::pointLerp(cubeCorners[a1], cubeCorners[b1], m_surfaceValue);
		tri[1] = MarchingCubeData::pointLerp(cubeCorners[a0], cubeCorners[b0], m_surfaceValue);
		tri[2] = MarchingCubeData::pointLerp(cubeCorners[a2], cubeCorners[b2], m_surfaceValue);

		Vector3 norm;
		norm = MarchingCubeData::getNormal(tri[0], tri[1], tri[2]);
		VertexData vertexData;

		for (int ip = 0; ip < 3; ip++)
		{
			vertexData.position = tri[ip];
			vertexData.normal = norm;

			m_vertexBuffer.push_back(vertexData);
		}
	}
}

void MarchingCube::fillPipelineInstances()
{
	m_pipelineInstances.resize(1);
	std::shared_ptr<PipelineInstance> instance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubes);
	instance->setVertexBuffer(0, m_vertexBuffer);

	instance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);

	instance->setVertexDrawCall(m_vertexBuffer.size());


	m_pipelineInstances[0] = instance;
}

void MarchingCube::_draw(const float4x4& matrix)
{
	updateMatrixBuffer(matrix);
	for (size_t i = 0; i < m_pipelineInstances.size(); i++)
	{
		Graphics::getInstance()->pushPipelineInstance_Opaque(m_pipelineInstances[i]);
	}
}

void MarchingCube::_drawShadow(const float4x4& matrix)
{
}

MarchingCube::MarchingCube()
{
	m_sizeX = 0;
	m_sizeY = 0;
	m_sizeZ = 0;
	m_totalSize = 0;
	m_surfaceValue = 0.f;
	m_destroyValue = 10.f;
	m_cubeLength = 1.f;
}

MarchingCube::~MarchingCube()
{
}

/* Simple placeholder data generation function.
	Creates a sphere. */
void MarchingCube::generateData_placeholderVersion(int sizeX, int sizeY, int sizeZ)
{
	initDataTexture(sizeX, sizeY, sizeZ);

	float boundSize = 10;
	float planetRadius = 4;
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

				// Sphere
				//float3 worldPos = ((id / dataSizeMinusOne) - float3(0.5, 0.5, 0.5)) * boundSize;
				//float distFromCentre = worldPos.Length();
				//float mapValue = distFromCentre - planetRadius;

				// Cheese
				float radius = (sizeX + sizeZ) / 2.f;
				float angle = 3 / 3.5f;
				float2 pos(ix, iz);
				float2 posNorm(pos);
				posNorm.Normalize();
				float2 one(1, 1);
				one.Normalize();

				if (pos.Length() < radius && posNorm.Dot(one) > angle)
					setTerrainPixel(ix, iy, iz, -10);
				else
					setTerrainPixel(ix, iy, iz, 10);

				if(iy < 1 || (sizeY-1) < iy)
					setTerrainPixel(ix, iy, iz, 10);
			}
		}
	}

	//Create cheese holes
	for (size_t i = 0; i < 30; i++)
	{
		float x = RandomFloat(0.0f, 1.0f);
		float y = RandomFloat(0.0f, 1.0f);
		float z = RandomFloat(0.0f, 1.0f);
		float strength = 4;
		destroySphere(float3(x, y, z), strength);
	}

	//ErrorLogger::log("Printing data:");
	//for (size_t z = 0; z < sizeZ; z++)
	//{
	//	for (size_t y = 0; y < sizeY; y++)
	//	{
	//		std::string str = "";
	//		for (size_t x = 0; x < sizeX; x++)
	//		{
	//			str.append("  "+to_string(getTerrainPixel(x, y, z)));
	//		}
	//		ErrorLogger::log(str);
	//	}
	//	ErrorLogger::log("");
	//}
}

void MarchingCube::runMarchingCubes()
{
	m_cbuffer_matrix.init();	// temp lösning
	m_vertexBuffer.clear();		// empty buffer so things can disapear when destroyed
	int xCubeCount = m_sizeX / m_cubeLength;
	int yCubeCount = m_sizeY / m_cubeLength;
	int zCubeCount = m_sizeZ / m_cubeLength;
	for (int iz = 0; iz < zCubeCount; iz++)
	{
		for (int iy = 0; iy < yCubeCount; iy++)
		{
			for (int ix = 0; ix < xCubeCount; ix++)
			{
				singleMarchCube(ix, iy, iz);
				int count = m_vertexBuffer.size();
			}
		}
	}

	bool setOriginAtCenter = true;
	if (setOriginAtCenter)
	{
		for (size_t i = 0; i < m_vertexBuffer.size(); i++)
		{
			m_vertexBuffer[i].position.x -= m_sizeX/2;
			m_vertexBuffer[i].position.y -= m_sizeY/2;
			m_vertexBuffer[i].position.z -= m_sizeZ/2;
		}
	}
	m_vertexBuffer.updateBuffer();
	fillPipelineInstances();
}

void MarchingCube::destroySphere(float3 worldPos, float radius)
{
	// translate worldPos to terrainData's local position. (Assumes terrain is not rotated)	
	float3 localPos = (worldPos - getPosition()) / getScale();
	// raise destruction
	for (int iz = max(0, roundf(localPos.z - radius)); roundf(iz < localPos.z + radius); iz++)
	{
		for (int iy = max(0, roundf(localPos.y - radius)); roundf(iy < localPos.y + radius); iy++)
		{
			for (int ix = max(0, roundf(localPos.x - radius)); roundf(ix < localPos.x + radius); ix++)
			{
				if ((localPos - float3(ix, iy, iz)).Length() < radius)
				{
					setTerrainPixel(ix, iy, iz, m_destroyValue);
				}
			}
		}
	}

	// update terrain
	runMarchingCubes();
}

BoundingBox MarchingCube::getLocalBoundingBox() const
{
	return BoundingBox();
}
