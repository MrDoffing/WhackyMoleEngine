#pragma once
#include "MarchingCube.h"

// Creates and handles the marching cubes and the terrain data
// The terrain can have custom scale, but is assumed to have default position and rotation.
class MarchingCubeHandler: public DrawableObject
{
private:
	static const int s_nrCubes = 8;
	MarchingCube m_mcs[s_nrCubes][s_nrCubes][s_nrCubes];
	std::vector<int3> m_marchingCubeQueue;


	std::shared_ptr<float[]> m_terrainData;	// Basicly a 3D texture
	int m_sizeX;
	int m_sizeY;
	int m_sizeZ;
	int m_totalSize;

	float m_surfaceValue; // is right now hardcoded both here and in MarchingCube
	float m_destroyValue; // is right now hardcoded both here and in MarchingCube
private:
	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, float value);
	float getTerrainPixel(int x, int y, int z) const;
	//float sampleTerrain(float x, float y, float z) const;// interpolates values. More explensive but should get smoother diagonals

	float3 translateWorldToDataSpace(float3 worldPos);

	// override Drawable
	virtual void _draw(const float4x4& matrix);
	virtual void _drawShadow(const float4x4& matrix) {};
public:
	MarchingCubeHandler();
	~MarchingCubeHandler();

	// MC handling
	void initCubes();

	// Mech creating
	void runAllMarchingCubes();
	void runQueuedMarchingCubes();

	// data reading
	void setTerrainData(int sizeX, int sizeY, int sizeZ, float arr[]);
	void setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<float[]> sp);

	// Generates data. Sizes will be per cube, so i total multiplied by 10 (nrCubes)
	void generateData_sphere(int sizeX, int sizeY, int sizeZ);
	void generateData_cheese(int sizeX, int sizeY, int sizeZ);

	// Destroy terrain in a sphere. Radius unit is in data cells
	void destroySphere(float3 worldPos, float radius);

	/* idea:
	 void damageSphere(float3 worldPos, float radius, float strength);
	 where the bomb will not just destroy an even sphere but based on how damaged the terrain is.
	 Should make more natural looking explosion tunnels.
	 Moreover we could add falloff so the explosion damages the terrain closer to the explosion's centre.
	*/

	// check terrain (maybe used for terrain interactions)
	float getTerrainValue(float3 worldPos);
	bool isInGround(float3 worldPos);

	// Override Drawable
	virtual DirectX::BoundingBox getLocalBoundingBox() const { return DirectX::BoundingBox(); };
};

