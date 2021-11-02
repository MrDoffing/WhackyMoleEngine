#pragma once
#include "MarchingCube.h"
#include "CullingTrees.h"
#include "CaveCarver.h"
#include "SceneItem.h"

// forward decarations
class Physics;

struct ScanningProperties {
	float3 origin;
	float padding = 0;
	float4 colorFront = float4(0, 0, 0.2f, 1);
	float4 colorSide = float4(0, 0.2f, 0, 1);
	float radiusMax = 0;
	float radiusMid = 0;
	float radiusMin = 0;
	float transparency = 0;
};

// Creates and handles the marching cubes and the terrain data
class MarchingCubeHandler : public DrawableObject, public SceneItem
{
public:
	struct CubeRayCastInfo {
		size_t totalCubes;
		size_t culledCubes;
		size_t rayIntersectedCubes;
		size_t loopIterations;
		size_t totalTriangles;
		size_t culledTriangles;
	};
private:
	static const int s_nrCubes = 16;
	MarchingCube m_mcs[s_nrCubes][s_nrCubes][s_nrCubes];

	std::vector<int3> m_marchingCubeQueue;

	Octree<MarchingCube*> m_octree; // contains references to marching cube chunks
	CubeRayCastInfo m_rayInfo;

	std::shared_ptr<TERRAINDATATYPE[]> m_terrainData;	// Basicly a 3D texture
	int m_sizeX;
	int m_sizeY;
	int m_sizeZ;
	int m_totalSize;

	float m_surfaceValue; // is right now hardcoded both here and in MarchingCube
	float m_destroyValue; // is right now hardcoded both here and in MarchingCube

	// Colors
	ConstantBuffer<TerrainColor> m_cbuffer_terrainColor;
	TerrainColor m_terrainColorData;

	// Scanner
	ConstantBuffer<ScanningProperties> m_cbuffer_scannerProperties;
	float m_scannerAnimationTimer = 1.f; // keeps track of animation
	float m_scannerCooldownTimer = 0; // keeps track of cooldown
	float m_scannerCooldown = 0.f; // time until scanner can be activated again (after animation is finished)
	float m_scannerAnimationLength = 1.5f; // how long the animation takes (in seconds)
	float m_scannerForwardFalloffDistance = 0.25f; // additional distance to fade hologram edge
	float m_scannerMaxDistance = 7; // scanner range
	float m_scannerTransparencyFalloffThreshold = 0.7f; // threshold on animation when the hologram should start to fade
	float m_scannerAnimationPower = 4; // scanner speed

	std::vector<CaveCarver::StructurePoint> m_structurePoints;		// Structure points used in carving algorithm
	std::vector<float3> m_playerSpawnPositions;						// The generated player spawn positions
private:
	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, TERRAINDATATYPE value);
	TERRAINDATATYPE getTerrainPixel(int x, int y, int z) const;
	//float sampleTerrain(float x, float y, float z) const;// idea: interpolates values. More explensive but should get smoother diagonals

	float3 translateWorldToDataSpace(float3 worldPos);

	// override Drawable
	virtual void _draw(const float4x4& matrix);
	virtual void _drawShadow(const float4x4& matrix) {};
public:
	MarchingCubeHandler();
	~MarchingCubeHandler();

	void init(int sizeX, int sizeY, int sizeZ, float scale);
	void initTerrainColorData();
	void update(double dt);

	// Octree
	void initOctree();
	/*
	Raycast against terrain mesh (good for long distance, use short raycast for short distances).
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	/*
	Raycast against terrain mesh (Optimized for short distances).
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool shortRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	/* Returns information on latest raycast call */
	CubeRayCastInfo getRayCastInfo() const;

	// MC handling
	void initCubes();

	// Mech creating
	void runAllMarchingCubes(Physics& physics);
	void runQueuedMarchingCubes(Physics& physics);
	// without physics
	void runAllMarchingCubes();
	void runQueuedMarchingCubes();

	// data reading
	void setTerrainData(int sizeX, int sizeY, int sizeZ, TERRAINDATATYPE arr[]);
	void setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<TERRAINDATATYPE[]> sp);

	const std::vector<CaveCarver::StructurePoint>& getStructurePoints() const;
	const std::vector<float3>& getPlayerSpawnPositions() const;

	void drawStructurePoints();

	// Generates data. 
	void generateData_sphere();
	void generateData_cheese();
	void generateData_fill();

	
	/*  @param nrOfPlayers The amount of player spawn caves to create
		@param seed The seed to use for generating terrain
		@param nrCaveSizes The sizes number of caves of different sizes. With index 0 representing smaller caves and bigger with each index. */
	void generateData_testCave(int nrOfPlayers = 2, unsigned int seed = rand(), int3 nrCaveSizes=int3(10,0,0));

	// Destroy terrain in a sphere. Radius unit is in data cells
	void destroySphere(float3 worldPos, float radius);
	void damageSphere(float3 worldPos, float radius, TERRAINDATATYPE strength);
	void damageCylinder(float3 worldPos, float radius = 0.5f, float height = 0.5f, TERRAINDATATYPE strength = 180);

	// check terrain (maybe used for terrain interactions)
	float getTerrainValue(float3 worldPos);
	bool isInGround(float3 worldPos);

	float getTriangleMeshSize();
	float getTerrainDataSize();

	// Override Drawable
	virtual DirectX::BoundingBox getLocalBoundingBox() const { return DirectX::BoundingBox(); };

	/*
	Get scanners cooldown between [0, 1]. 0 = ready to use.
	Returns -1 if scanner is active.
	*/
	float getScannerCooldown() const;
};

