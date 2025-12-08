#pragma once
#include "MarchingCube.h"
#include "CullingTrees.h"
#include "DrawableOctree.h"
#include "CaveCarver.h"
#include "GameObject.h"
#include "MeshRepository.h"
#include "SoundEntity.h"
#include "Timer.h"

#define MINERALS_PER_VOLUME_UNIT 20.f

// forward decarations
class Physics;
class PathfindingManager;

// Creates and handles the marching cubes and the terrain data
class MarchingCubeHandler : public GameObject, public EventListener
{
private:
	friend PathfindingManager;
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
	enum NetworkMessage {
		SphereDestruction
	};

	static const int s_nrCubes = 16;
	static const int s_totalCubes = s_nrCubes * s_nrCubes * s_nrCubes;
	MarchingCube m_mcs[s_nrCubes][s_nrCubes][s_nrCubes];

	struct DecorCollection {
		std::string m_name;
		Resource<Mesh> resource;
		struct DecorInstance {
			float4x4 matrix;
			float3 color;
			bool drawed = false; // keeps track if instance has been drawed during frame
			bool visibility = true; // determines if instance is visible
		};
		std::vector<DecorInstance> m_instances;
		DecorCollection(std::string name = "") : m_name(name) {
			resource = MeshRepository::getInstance()->get(name, false);
		}
	};
	std::vector<DecorCollection> m_decor;

	std::bitset<s_totalCubes> m_marchingCubeQueueLookup; // quick way of checking if cube data is updated. Used together with queue.
	std::vector<int3> m_marchingCubeQueue;
	std::list<int3> m_oldIDs;	// last frame's active IDs

	struct OctreeItem {
		MarchingCube* mcPtr = nullptr;
		struct DecorRef {
			size_t decorCollIdx = 0;
			size_t decorInstIdx = 0;
		};
		std::vector<DecorRef> decorRefs;
	};
	std::shared_ptr<DrawableOctree<OctreeItem>> m_octree = std::make_shared<DrawableOctree<OctreeItem>>(); // contains references to marching cube chunks
	CubeRayCastInfo m_rayInfo = { 0 };

	std::shared_ptr<MCVoxel[]> m_terrainData;	// Basicly a 3D texture
	int m_sizeX;
	int m_sizeY;
	int m_sizeZ;
	int m_totalSize;

	float m_surfaceValue; // is right now hardcoded both here and in MarchingCube
	float m_destroyValue; // is right now hardcoded both here and in MarchingCube

	// Colors	
	ConstantBuffer<TerrainColor> m_cbuffer_terrainColor;
	const float m_diggHoleRecoverySpeed = 0.02f;
	const float m_diggHoleRadiusModifier = m_diggHoleRecoverySpeed * 8.f;
	std::vector<float4> m_diggHoles;	// diggholes. xyz: pos, w: radius.  // purpose: lots of slots on cpu, frustumcull and send to gpu. Will allow for more destructive tools such as lasercanon, and slower regrowth if we want.

	// Scanner
	enum ScannerState {
		Scan_Inactive,
		Scan_Active,
		Scan_Fade
	} m_scanningState = Scan_Inactive;

	ConstantBuffer<ScanningProperties>& m_cbuffer_scannerProperties;
	const float m_scannerBaseMaxDistance = 7.0f;
	const float m_scannerPowerupMaxDistance = 10.f;
	float m_scannerMaxCooldown = 4.0f;
	float m_scannerCooldown = 0;
	bool m_waitForCooldown = false;
	float m_scannerAlphaTimer = 0; // keeps track of alpha fade animation
	float m_scannerActivationTimer = 0;
	const float m_scannerAlphaFadeTime = 0.5f; // time length of fade
	const float m_scannerMinimumActivationTime = 1.f; // time until alpha starts to fade
	float m_scannerAnimationTimer = 0; // keeps track of animation
	const float m_scannerAnimationLength = 1.5f; // how long the animation takes (in seconds)
	const float m_scannerForwardFalloffDistance = 0.25f; // additional distance to fade hologram edge
	float m_scannerMaxDistance = m_scannerBaseMaxDistance; // scanner range
	const float m_scannerAnimationPower = 4; // scanner speed
	bool m_scannerUnlimitedCooldown = false;
	SoundEntity m_sound_scanning;

	const double m_depositPingInterval = 0.4;
	Timer m_depositPingTimer;
	std::vector<float3> m_depositStationsPos;

	std::vector<CaveCarver::StructurePoint> m_structurePoints;		// Structure points used in carving algorithm
	std::vector<float3> m_playerSpawnPositions;						// The generated player spawn positions

	unsigned int m_latestSeed = 0;
	struct ImGuiEditInfo {
		int seed = 0;
		int size = 60;
		float scale = 10.f;
	} editInfo;

	struct VoronoiColoringParams {
		int nrOfPalettePoints = 16;	//we have 8 different color compinations in the mineral class, 16 made the cave a bit more diverse
		int nrOfVoronoiPoints = 2000;
		float paletteBlurExponent = 10000.f;
	} m_voronoiColoringParams;
	std::vector<VoronoiPoint> m_voronoiPoints;
	void setupVoronoiColoring();
	void updateVoronoiColoring();

	struct ProtectedArea {
		float3 worldPos;
		float worldRadius;
	};
	std::map<size_t, ProtectedArea> m_protectedAreas;
	size_t m_protectedAreaIdGen = 1; // 0 is invalid

private:

	void initDataTexture(int sizeX, int sizeY, int sizeZ);
	void setTerrainPixel(int x, int y, int z, MCVoxel value);
	MCVoxel getTerrainPixel(int x, int y, int z) const;
	MCVoxel getTerrainPixel(float3 pos) const;

	float translateWorldLengthToDataSpace(float worldLength) const;
	float3 translateWorldToDataSpace(float3 worldPos) const;
	float3 translateWorldToLocalSpace(float3 worldPos) const;
	float3 translateDataToWorldSpace(int3 dataIdx) const;
	float3 translateLocalToWorldSpace(float3 localPos) const;

	// Adds cube index to update queue.
	// Returns true if added to queue.
	bool queueMarchingCube(int3 cubeIdx);
	// Adds pixel's cube index to update queue and aand adjacent cubes the pixel is edgeing.
	// Returns true if added to queue.
	bool queueMarchingCube_pixelIndex(int3 pixelIdx);

	// override Drawable
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onInternalMessage(int type, DataStream& message) override;

	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

	void eraseDecor_sphere(float3 worldPos, float radius);
	void addDiggHole(float3 worldPos, float radius);
	void updateMossDisplacements();
	void updateMoss(float dt);
	void setMossQuality(MossQualityChangedEvent::MossQualitySetting);
public:
	MarchingCubeHandler();
	~MarchingCubeHandler();

	void imgui_edit() override;
	virtual void onEvent(const Event* e) override;


	void init(int sizeX, int sizeY, int sizeZ, float scale);
	void initTerrainColorData();
	void clearDiggHoles();
	void displayImguiShaderSettings();

	float3 getDataFieldFlow(float3 worldPos, float localGridStepSize = 1.f); // gets normal based on neighboring data cells, based on central difference
	float3 getDataFieldFlow(int3 pixelIdx, float localGridStepSize = 1.f); // gets normal based on neighboring data cells, based on central difference
	void visualizeDataField();

	float3 sampleTerrainColor(float3 worldPosition);
	float3 sampleTerrainColor_localSpace(float3 localPosition);

	// Octree
	void initOctree();
	/*
	Raycast against terrain mesh (good for long distance, use short raycast for short distances).
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	bool longRaycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	/*
	Raycast against terrain mesh (Optimized for short distances).
	Returns true if ray collided with any triangles.
	Parameter 'distance' defines the ray length and will also be overwritten by the rays collision distance.
	Parameters 'intersectionPosition' and 'intersectionNormal' will be overwritten by the rays intersection point and normal of collision surface.
	*/
	bool shortRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);
	bool shortRaycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	bool raycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) override;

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
	void setTerrainData(int sizeX, int sizeY, int sizeZ, MCVoxel arr[]);
	void setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<MCVoxel[]> sp);

	const std::vector<CaveCarver::StructurePoint>& getStructurePoints() const;
	const std::vector<float3>& getPlayerSpawnPositions() const;

	void drawStructurePoints();

	// Generates data. 
	void generateData_cheese();
	void generateData_fill();

	void generateData_testCave(int nrOfPlayers = 2, unsigned int seed = rand());

	void placeDecor();

	// Updates each voxel in sphere volume based on lambda. Will regenerate affected MC cubes.
	void forEachVoxelInVolume(float3 worldPos, float worldRadius, std::function<void(MCVoxel& voxel, float distanceFromCenter)> func);
	// Reads each voxel in sphere volume.
	void forEachVoxelInVolume(float3 worldPos, float worldRadius, std::function<void(MCVoxel voxel, float distanceFromCenter)> func);
	// return world size of one voxel.
	float3 getVoxelSize() const;

	// Destroy terrain in a sphere
	void damageSphere(float3 worldPos, float worldRadius, float smoothingDataRange = 1.f);
	void damageSphere(float3 worldPos, float worldRadius, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& destroyedComponents);
	void placeSphere(float3 worldPos, float worldRadius, float strength, float smoothingDataRange = 1.f);
	void damageSphereAtEdge(float3 worldPos, float worldRadius, float strength, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& destroyedComponents);
	void placeSphereAtEdge(float3 worldPos, float worldRadius, float strength, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& createdComponents);
	void checkComponentDestruction(float3 worldPos, float worldRadius, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& destroyedComponents) const;
	void damageCylinder(float3 worldPos, float radius = 0.5f, float height = 0.5f, UINT8 strength = 180);
	void smoothTerrain();
	void syncSphereDestruction(float3 worldPos, float worldRadius, float smoothingDataRange); // Note: As of now, works for both host and clients

	/* Protected Areas Api */
	// Updates protection area. Adds protection area if id is zero and writes it with new id.
	void updateProtectedArea(size_t& protectedAreaId, float3 worldPos, float worldRadius);
	// remove protection area. Resets id.
	void removeProtectedArea(size_t& protectedAreaId);

	void addFoamPlatform(float3 worldPos, float radius, float height, UINT8 strength = 180);

	// check terrain (maybe used for terrain interactions)
	// Returns normalized value of estimated terrain on point between [0, 1].
	float getTerrainValue(float3 worldPos) const;
	bool isInGround(float3 worldPos) const;
	bool isOnEdge(int3 nodeIndex) const;
	bool isInsideEdge(int3 nodeIndex) const;
	bool isOnEdge(float3 worldPos) const;
	// returns average normalized node value in sphere area
	float getAvgNormTerrainValueInArea(float3 worldPos, float worldRadius);
	bool findWalkablePosInArea(float3 worldPosition, float worldRadius, float angleThreshold, float3& walkablePos);

	float getTriangleMeshSize();
	float getTerrainDataSize() const;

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
	void setScannerPowerupState(bool state);

	void relayColorToGraphics();	// depricated
};

