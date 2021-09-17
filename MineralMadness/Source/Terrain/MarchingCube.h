#pragma once
#include "Drawable.h"
#include "PipelineState.h"

class MarchingCube : public DrawableObject
{
	struct VertexData {
		float3 position;
		float3 normal;
	};


private:
	// Terrain data
	std::shared_ptr<float[]> m_terrainData;	// Basicly a 3D texture
	int m_sizeX;	// texture sizes
	int m_sizeY;	// texture sizes
	int m_sizeZ;	// texture sizes
	int m_totalSize;


	// Marching stuff
	float m_surfaceValue;	// At what density value a surface will be rendered
	float m_destroyValue;   // Set value to this after when destroyed
	bool m_dataHasChanged;

	//std::vector<VertexData> m_verticeData;
	VertexBuffer<VertexData> m_vertexBuffer;

	// Graphics
	std::vector<std::shared_ptr< PipelineInstance>> m_pipelineInstances;

private:
	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, float value);
	float getTerrainPixel(int x, int y, int z) const;	
	float sampleTerrain(float x, float y, float z) const;// interpolates values. More explensive but should get smoother diagonals

	float3 translateWorldToDataSpace(float3 worldPos);

	void singleMarchCube(int x, int y, int z);

	void fillPipelineInstances();
	// override parents
	void _draw(const float4x4& matrix) override;	// emtpy
	void _drawShadow(const float4x4& matrix) override; // empty
public:
	MarchingCube();
	~MarchingCube();

	// data generation
	void generateData_sphere(int sizeX, int sizeY, int sizeZ);
	void generateData_cheese(int sizeX, int sizeY, int sizeZ);

	// data reading
	void setTerrainData(int sizeX, int sizeY, int sizeZ, float arr[]);
	void setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<float[]> sp);

	// mesh generation
	void runMarchingCubes();

	// Destroy terrain in a sphere. Radius unit is in data cells
	void destroySphere(float3 worldPos, float radius, bool updateMesh = true);
	
	/* idea:
	 void damageSphere(float3 worldPos, float radius, float strength);
	 where the bomb will not just destroy an even sphere but based on how damaged the terrain is.
	 Should make more natural looking explosion tunnels.
	 Moreover we could add falloff so the explosion damages the terrain closer to the explosion's centre.
	*/

	// check terrain (maybe used for terrain interactions)
	float getTerrainValue(float3 worldPos);
	bool isInGround(float3 worldPos);

	// override parents
	DirectX::BoundingBox getLocalBoundingBox() const override; // empty
};

// TODO: Rewrite singleMarchingCube to use float coordinates + scale as input. 