#pragma once
#include "MarchingCube.h"

// Creates and handles the marching cubes and the terrain data
// The terrain can have custom scale, but is assumed to have default position and rotation.
class MarchingCubeHandler
{
private:
	static const int s_nrCubes = 8;
	MarchingCube m_mcs[s_nrCubes][s_nrCubes][s_nrCubes];
	float3 m_scale;	

	std::shared_ptr<float[]> m_terrainData;	// Basicly a 3D texture
	int m_sizeX;
	int m_sizeY;
	int m_sizeZ;
	int m_totalSize;

	float m_surfaceValue;
	float m_destroyValue;
private:
	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, float value);
	float getTerrainPixel(int x, int y, int z) const;
	//float sampleTerrain(float x, float y, float z) const;// interpolates values. More explensive but should get smoother diagonals

	float3 translateWorldToDataSpace(float3 worldPos);
public:
	MarchingCubeHandler();
	~MarchingCubeHandler();

	// MC handling
	void initCubes(float3 scale);
	void draw();

	// Mech creating
	void runAllMarchingCubes();

	// data reading
	void setTerrainData(int sizeX, int sizeY, int sizeZ, float arr[]);
	void setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<float[]> sp);

	// Generates data. Sizes will be per cube, so i total multiplied by 10 (nrCubes)
	void generateData_sphere(int sizeX, int sizeY, int sizeZ);
	void generateData_cheese(int sizeX, int sizeY, int sizeZ);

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
};

