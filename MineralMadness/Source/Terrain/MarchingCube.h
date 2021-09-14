#pragma once
#include "Drawable.h"

class MarchingCube //: DrawableObject
{
private:
	// Terrain data
	std::unique_ptr<float[]> m_terrainData;	// Basicly a 3D texture
	int m_sizeX;	// texture sizes
	int m_sizeY;	// texture sizes
	int m_sizeZ;	// texture sizes
	int m_totalSize;

	// Mesh stuff
	float m_surfaceValue;	// At what density value a surface will be rendered
	float m_cubeLength;		// The side length of a marching cube
	std::vector<float3> m_verticeData;
	std::vector<float3> m_normalData;

	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, float value);
	float getTerrainPixel(int x, int y, int z) const;

	void singleMarchCube(int x, int y, int z);
public:
	MarchingCube();
	~MarchingCube();

	// data generation
	void generateData_placeholderVersion(int sizeX, int sizeY, int sizeZ);

	// mesh generation
	void runMarchingCubes();
};

// TODO: Rewrite singleMarchingCube to use float coordinates + scale as input. 