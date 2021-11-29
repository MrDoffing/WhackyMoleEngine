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

class Physics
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

	physx::PxRigidDynamic* generateTriangleMeshCollider(const std::vector<float3> &vertexData, float3 position, float3 scale, float staticFriction = 0.5f, float dynamicFriction = 0.5f, float restitution = 0);
	physx::PxController* createCharacterController(physx::PxUserControllerHitReport* hit, physx::PxControllerBehaviorCallback* behavior, float3 pos = float3(0, 0, 0));
};