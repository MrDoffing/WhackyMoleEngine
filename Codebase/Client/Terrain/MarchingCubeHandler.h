#pragma once
#include "MarchingCube.h"
#include "CullingTrees.h"
#include "DrawableOctree.h"
#include "CaveCarver.h"
#include "GameObject.h"

// forward decarations
class Physics;

struct ScanningProperties {
	float3 origin;
	float timer = 0;
	float4 colorFront = float4(0, 0, 0.2f, 1);
	float4 colorSide = float4(0, 0.2f, 0, 1);
	float radiusMax = 0;
	float radiusMid = 0;
	float radiusMin = 0;
	float transparency = 0;
};

// Creates and handles the marching cubes and the terrain data
class MarchingCubeHandler : public GameObject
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
	std::list<int3> m_oldIDs;	// last frame's active IDs

	std::shared_ptr<DrawableOctree<MarchingCube*>> m_octree = std::make_shared<DrawableOctree<MarchingCube*>>(); // contains references to marching cube chunks
	CubeRayCastInfo m_rayInfo = { 0 };

	std::shared_ptr<TERRAINDATATYPE[]> m_terrainData;	// Basicly a 3D texture
	int m_sizeX;
	int m_sizeY;
	int m_sizeZ;
	int m_totalSize;

	float m_surfaceValue; // is right now hardcoded both here and in MarchingCube
	float m_destroyValue; // is right now hardcoded both here and in MarchingCube

	struct CellInfo {
		bool filled;
		bool edge;
	};
	std::vector<std::vector<std::vector<CellInfo>>> m_cells;

	// Colors
	ConstantBuffer<TerrainColor> m_cbuffer_terrainColor;
	TerrainColor m_terrainColorData;

	// Scanner
	enum ScannerState {
		Scan_Inactive,
		Scan_Active,
		Scan_Fade
	} m_scanningState = Scan_Inactive;

	ConstantBuffer<ScanningProperties> m_cbuffer_scannerProperties;
	float m_scannerMaxCooldown = 4.f;
	float m_scannerCooldown = 0;
	bool m_waitForCooldown = false;
	float m_scannerAlphaTimer = 0; // keeps track of alpha fade animation
	float m_scannerActivationTimer = 0;
	const float m_scannerAlphaFadeTime = 0.5f; // time length of fade
	const float m_scannerMinimumActivationTime = 1.f; // time until alpha starts to fade
	float m_scannerAnimationTimer = 0; // keeps track of animation
	const float m_scannerAnimationLength = 1.5f; // how long the animation takes (in seconds)
	const float m_scannerForwardFalloffDistance = 0.25f; // additional distance to fade hologram edge
	const float m_scannerMaxDistance = 7; // scanner range
	const float m_scannerAnimationPower = 4; // scanner speed

	std::vector<CaveCarver::StructurePoint> m_structurePoints;		// Structure points used in carving algorithm
	std::vector<float3> m_playerSpawnPositions;						// The generated player spawn positions

private:
	struct GridCell {
		int beginCost = 0;
		int endCost = 0;
		int3 previousCell = int3(0, 0, 0);
		bool searched = false;
	};
	struct AStarCell {
		int3 gridIndex;
		GridCell* cell = nullptr;
	};

	const int m_openSpaceWeight = 40; // open spaces is very expensive to cross
	const int m_filledSpaceWeight = 10; // filled spaces is cheap to cross
	const int m_edgeSpaceWeight = 1; // filled spaces is cheap to cross
	const int m_destinationWeight = 5; // gaining distance to target is more valuable than searching alternative routes

	std::vector<GridCell> m_pathfinging_grid;
	std::vector<AStarCell> m_pathfinding_openList;
	int3 m_pathfinding_start, m_pathfinding_end;
	bool m_pathfinding_searching = false;

	static int compare(const void* a, const void* b) {
		return (*(int*)a - *(int*)b);
	}
	static int compareAStarCells(const void* a, const void* b) {
		MarchingCubeHandler::AStarCell* ca = (MarchingCubeHandler::AStarCell*)a;
		MarchingCubeHandler::AStarCell* cb = (MarchingCubeHandler::AStarCell*)b;
		int diff = (ca->cell->beginCost + ca->cell->endCost) - (cb->cell->beginCost + cb->cell->endCost);
		if (diff == 0)
			return -(ca->cell->endCost - cb->cell->endCost);
		else
			return -diff;
	}
	static int linearizeGridIndex(int3 gridIndex, int3 gridSize) {
		return (gridIndex.x + gridIndex.y * gridSize.x + gridIndex.z * gridSize.x * gridSize.y);
	}
	static int calcCellDistanceCost(int3 begin, int3 end) {
		int3 diff = end - begin;
		diff.x = abs(diff.x);
		diff.y = abs(diff.y);
		diff.z = abs(diff.z);

		std::vector<int> sortedValues = { diff.x, diff.y, diff.z };
		qsort(sortedValues.data(), sortedValues.size(), sizeof(int), compare);

		int cost = 0;
		static const std::vector<int> costs = { 17, 14, 10 };
		int acc = 0;
		for (size_t i = 0; i < sortedValues.size(); i++)
		{
			int value = sortedValues[i] - acc;
			cost += value * costs[i];
			acc += value;
		}
		return cost;
	}

private:
	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, TERRAINDATATYPE value);
	TERRAINDATATYPE getTerrainPixel(int x, int y, int z) const;
	TERRAINDATATYPE getTerrainPixel(float3 pos) const;

	float3 translateWorldToDataSpace(float3 worldPos) const;
	float3 translateWorldToLocalSpace(float3 worldPos) const;

	// override Drawable
	void _draw(const float4x4& matrix) override;

public:
	MarchingCubeHandler();
	~MarchingCubeHandler();

	void init(int sizeX, int sizeY, int sizeZ, float scale);
	void initTerrainColorData();

	void update(double dt) override;

	std::vector<int3> pathfind(int3 start, int3 end, float timeout = -1) const;
	std::vector<float3> pathfind(float3 start, float3 end, float timeout = -1);

	std::vector<int3> pathfind_edge(int3 start, int3 end, float timeout = -1) const;
	std::vector<float3> pathfind_edge(float3 start, float3 end, float timeout = -1);

	float3 getDataFieldFlow(float3 worldPos, float localGridStepSize = 1.f); // gets normal based on neighboring data cells, based on central difference
	void visualizeDataField();

	// Pathfinding methods for debugging purposes
	void beginPathfinding(float3 start, float3 end);
	void iteratePathfinding();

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
	/* Returns the distance between two points that is obstructed by the terrain */
	float measureWallThickness(float3 point1, float3 point2);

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

	void generateData_testCave(int nrOfPlayers = 2, unsigned int seed = rand());

	// Destroy terrain in a sphere. Radius unit is in data cells
	void destroySphere(float3 worldPos, float radius);
	void damageSphere(float3 worldPos, float radius, TERRAINDATATYPE strength);
	void damageCylinder(float3 worldPos, float radius = 0.5f, float height = 0.5f, TERRAINDATATYPE strength = 180);

	// check terrain (maybe used for terrain interactions)
	float getTerrainValue(float3 worldPos) const;
	bool isInGround(float3 worldPos);
	bool isOnEdge(int3 nodeIndex) const;
	bool isOnEdge(float3 worldPos) const;

	float getTriangleMeshSize();
	float getTerrainDataSize();

	// Sets the physics of cubes near bombs active. 
	void updateCubesPhysicsActive();

	// Override Drawable
	virtual DirectX::BoundingBox getLocalBoundingBox() const { return DirectX::BoundingBox(); };

	/*
	Get scanners cooldown between [0, 1]. 0 = ready to use.
	Returns -1 if scanner is active.
	*/
	float getScannerCooldown() const;
	bool isScannerActive() const;
	bool isWaitingForScannerCooldown() const;

	float3 getTerrainColor() const;
	void relayColorToGraphics();
};

