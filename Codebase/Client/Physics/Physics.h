#pragma once
#include "DrawableMesh.h"
#include "PvdConnector.h"
#include "PlayerClient.h"

class SceneID
{
private:
	friend class Physics;
	int id;

public:
	SceneID()
	{
		id = -1;
	};
	int getID() const
	{
		return id;
	};
};

/*
Current setup for query filter:
word0: Reserved for collision
word1: Reserved for sweeps
             (word0)             (word1)
Groups:       0 1 2 3 4 5 6 7     0 1 2 3 4 5 6 7   
Minerals     |x|x| | | | | | |   | | | | | | | | |        
EnemyPlayer  | | |x|x| | | | |   |x| | | | | | | |                      
PlayerClient |x| |x| | | | | |   | | | | | | | | |                          
Dynamite     | |x| |x| | | | |   | | | | | | | | |  
DepositSt.   |x|x| | | | | | |   | | | | | | | | | 
BotPlayer    | | | | | | | | |   |x| | | | | | | | 
Other*       |x|x|x|x|x|x|x|x|   | | | | | | | | | 
* Others in this case refers to all other shapes not mentioned in table.
 - MarchingCube
 - MineralHotspot
 - ImpenetrableBox
 - Powerup (geode)

For simulation filter, everything collides with everything, no special cases.

*/

// Filter groups are used to specify groups that collides with each other.
// Used for both dynamic shape simulations and characther controller queries (e.g. PxFilterData and PxQueryFilterData structures)
// If two shapes subscribes to the same group, they will collide with each other.
enum FilterGroups : UINT32 {
	GROUP0 = (1 << 0),
	GROUP1 = (1 << 1),
	GROUP2 = (1 << 2),
	GROUP3 = (1 << 3),
	GROUP4 = (1 << 4),
	GROUP5 = (1 << 5),
	GROUP6 = (1 << 6),
	GROUP7 = (1 << 7),
	ALL = 0xffffffff
};

class Physics : public physx::PxSimulationEventCallback
{
private:
	static Physics m_this;
	double m_time = 0;

	// PhysX base
	physx::PxFoundation* m_foundation = nullptr;
	physx::PxPhysics* m_physicsBase = nullptr;
	physx::PxCooking* m_cooking = nullptr;
	physx::PxDefaultCpuDispatcher* m_cpuDispatcher = nullptr;

	// Scenes and scene specific objects
	std::vector<physx::PxControllerManager*> m_controlManagers;
	std::vector<std::shared_ptr<SceneID>> m_sceneIds;
	std::vector<physx::PxScene*> m_scenes;
	int m_activeSceneId;

	// Memory handling
	physx::PxDefaultErrorCallback m_defaultErrorCallback;
	physx::PxDefaultAllocator m_defaultAllocatorCallback;

	// PVD
	PvdConnector m_pvdConnector;

	// Placeholder stuff
	physx::PxMaterial* m_placeHolderMaterial = nullptr;	// needed because it sometimes failed when constantly remaking in function

	Physics();

public:
	~Physics();

	static Physics* get();
	physx::PxPhysics* getPhysicsBase();

	// Scene related functions
	std::shared_ptr<SceneID> createScene(float3 gravity = float3(0.0f, -9.81f, 0.0f));
	void setActiveScene(std::shared_ptr<SceneID> sceneId);
	void setActiveScene();
	physx::PxScene* getScene(std::shared_ptr<SceneID> sceneId);
	physx::PxScene* getScene();
	void destroyScene(std::shared_ptr<SceneID> sceneId);

	// General
	void update(double dt);
	void updatePvdInterface();
	void addActor(physx::PxActor* actor);
	void removeActor(physx::PxActor* actor);

	// Create functions
	physx::PxShape* createSphere(float radius, float3 material);
	physx::PxShape* createCapsule(float radius, float halfHight, float3 material);
	physx::PxShape* createBox(float3 halfWidths, float3 material);
	physx::PxShape* createPlane(float4 planeDef, float3 material);
	//physx::PxShape* createConvexShape();
	physx::PxShape* createTriangulatedShape(const std::vector<float3>& vertexData, float3 material, float3 scale = float3(1.0f, 1.0f, 1.0f));

	physx::PxRigidDynamic* generateTriangleMeshCollider(const std::vector<float3> &vertexData, float3 position, float3 scale, float3 material);
	physx::PxController* createCharacterController(physx::PxUserControllerHitReport* hit, physx::PxControllerBehaviorCallback* behavior, float3 pos = float3(0, 0, 0));

	/* PxSimulationEventCallback interface */ 
	void onConstraintBreak(physx::PxConstraintInfo* constraints, physx::PxU32 count) override {};
	void onWake(physx::PxActor** actors, physx::PxU32 count) override {};
	void onSleep(physx::PxActor** actors, physx::PxU32 count) override {};
	void onContact(const physx::PxContactPairHeader& pairHeader, const physx::PxContactPair* pairs, physx::PxU32 nbPairs) override;
	void onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count) override;
	void onAdvance(const physx::PxRigidBody* const* bodyBuffer, const physx::PxTransform* poseBuffer, const physx::PxU32 count) override {};

};