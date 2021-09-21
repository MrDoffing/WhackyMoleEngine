#pragma once
#include "Drawable.h"
#include "PipelineState.h"

// 3D Vector; 32 bit signed integer components
// taken from DirextXMath.h (XMINT3) to add equals operator
// Needed for a std::find operation
struct int3
{
	int32_t x;
	int32_t y;
	int32_t z;

	int3() = default;

	int3(const int3&) = default;
	int3& operator=(const int3&) = default;

	bool operator==(const int3& o) { return x == o.x && y == o.y && z == o.z; };

	int3(int3&&) = default;
	int3& operator=(int3&&) = default;

	XM_CONSTEXPR int3(int32_t _x, int32_t _y, int32_t _z) : x(_x), y(_y), z(_z) {}
	explicit int3(_In_reads_(3) const int32_t* pArray) : x(pArray[0]), y(pArray[1]), z(pArray[2]) {}
};


class MarchingCube : public DrawableObject
{
	struct VertexData {
		float3 position;
		float3 normal;
	};


private:
	// Terrain data
	static std::shared_ptr<float[]> s_terrainData;	// Basicly a 3D texture. This is a reference to the one in the handler
	int m_sizeX;	// How many data cells this marching cube uses
	int m_sizeY;	
	int m_sizeZ;	
		
	// Marching stuff
	float m_surfaceValue;	// At what density value a surface will be rendered
	float m_destroyValue;   // Set value to this after when destroyed
	bool m_dataHasChanged;

	// Graphics
	std::vector<std::shared_ptr< PipelineInstance>> m_pipelineInstances;
	VertexBuffer<VertexData> m_vertexBuffer;

	// Handling stuff
	int3 m_startDataPos;
	static int s_nrCubes;
private:
	//void initDataTexture(int sizeX, int sizeY, int sizeZ);
	//void setTerrainPixel(int x, int y, int z, float value);
	float getTerrainPixel(int x, int y, int z) const;	
	//float sampleTerrain(float x, float y, float z) const;// interpolates values. More explensive but should get smoother diagonals

	float3 translateWorldToDataSpace(float3 worldPos);

	void singleMarchCube(int x, int y, int z);

	void fillPipelineInstances();
	// override parents
	void _draw(const float4x4& matrix) override;	
	void _drawShadow(const float4x4& matrix) override; // empty
public:
	MarchingCube();
	~MarchingCube();

	// data generation
	//void generateData_sphere(int sizeX, int sizeY, int sizeZ);
	//void generateData_cheese(int sizeX, int sizeY, int sizeZ);

	// data reading
	//void setTerrainData(int sizeX, int sizeY, int sizeZ, float arr[]);
	//void setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<float[]> sp);

	// mesh generation
	void runMarchingCubes();

	// Destroy terrain in a sphere. Radius unit is in data cells
	//void destroySphere(float3 worldPos, float radius, bool updateMesh = true);
	
	/* idea:
	 void damageSphere(float3 worldPos, float radius, float strength);
	 where the bomb will not just destroy an even sphere but based on how damaged the terrain is.
	 Should make more natural looking explosion tunnels.
	 Moreover we could add falloff so the explosion damages the terrain closer to the explosion's centre.
	*/

	// check terrain (maybe used for terrain interactions)
	//float getTerrainValue(float3 worldPos);
	//bool isInGround(float3 worldPos);

	// handle stuff
	void setStartDataPos(int3 pos);
	static void setTerrainData(std::shared_ptr<float[]> data);
	static void setNrCubes(int nr);
	void setDataSizes(int x, int y, int z);
	void setDataSizes(int3 sizes);

	// override parents
	DirectX::BoundingBox getLocalBoundingBox() const override; // empty
};

// TODO: Rewrite singleMarchingCube to use float coordinates + scale as input. 