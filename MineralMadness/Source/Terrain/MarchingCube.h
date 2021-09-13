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

	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, float value);
	float getTerrainPixel(int x, int y, int z) const;
public:
	MarchingCube();
	~MarchingCube();

	void generateData_placeholderVersion(int sizeX, int sizeY, int sizeZ);

};

