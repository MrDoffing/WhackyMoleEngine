#pragma once
#include "DrawableMesh.h"
#include "PvdConnector.h"

class Physics: 
	public physx::PxUserControllerHitReport, public physx::PxControllerBehaviorCallback		// needed for character controller
{
private:
	//PhysX bas test
	physx::PxFoundation* m_foundation = nullptr;
	physx::PxPhysics* m_physicsBase = nullptr;
	physx::PxCooking* m_cooking = nullptr;
	physx::PxScene* m_scene = nullptr;
	physx::PxDefaultErrorCallback m_defaultErrorCallback;
	physx::PxDefaultAllocator m_defaultAllocatorCallback;
	physx::PxDefaultCpuDispatcher* m_cpuDispatcher = nullptr;

	PvdConnector m_pvdConnector;

	// Character controller
	physx::PxControllerManager* m_controllerManager;
	physx::PxController* m_characterController;
	const physx::PxFilterData* m_filterData;					// User-defined filter data for 'move' function. No, I don't know why it is const. It just was inte the sample
	physx::PxQueryFilterCallback* m_filterCallback;				// User-defined filter data for 'move' function
	physx::PxControllerFilterCallback* m_CCTFilterCallback;		// User-defined filter data for 'move' function

	std::vector<physx::PxRigidDynamic*> dynamicActors; 
	std::vector<physx::PxRigidStatic*> staticActors;

	std::vector<DrawableMesh*> testRenderObjects;
	std::vector<physx::PxTriangleMesh*> m_triangleMeshes; //Maybe should be map instead?

	// Placeholder stuff
	physx::PxMaterial* m_placeHolderMaterial;	// needed because it sometimes failed when constantly remaking in function
public:
	~Physics();

	physx::PxScene* getScene();
	physx::PxPhysics* getPhysics();

	void update(double dt);
	void draw();

	void initiatePhysX();
	void addDynamicActor(float3 position);
	void addStaticActor(float4 plane);
	physx::PxRigidDynamic* generateTriangleMeshCollider(const std::vector<float3> &vertexData, float3 position, float3 scale);

	physx::PxController* createCharacterController(float3 pos = float3(0,0,0));
	const physx::PxControllerFilters getControllerFilter() const; 

	// implements PxUserControllerHitReport
	virtual void onShapeHit(const physx::PxControllerShapeHit& hit);
	virtual void onControllerHit(const physx::PxControllersHit& hit);

	virtual void onObstacleHit(const physx::PxControllerObstacleHit& hit);

	// Implements PxControllerBehaviorCallback
	virtual physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor);
	virtual physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxController& controller);
	virtual physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxObstacle& obstacle);
};