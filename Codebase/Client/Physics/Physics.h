#pragma once

#include "DrawableMesh.h"

class Physics
{
private:
	//PhysX bas test
	physx::PxFoundation* m_foundation;
	physx::PxPhysics* m_physicsBase;
	physx::PxCooking* m_cooking;
	physx::PxScene* m_scene;
	physx::PxDefaultErrorCallback m_defaultErrorCallback;
	physx::PxDefaultAllocator m_defaultAllocatorCallback;
	physx::PxDefaultCpuDispatcher* CpuDispatcher;
	
	// Character controller
	physx::PxControllerManager* m_controllerManager;
	physx::PxController* m_characterController;
	const physx::PxFilterData* m_filterData;					// User-defined filter data for 'move' function
	physx::PxQueryFilterCallback* m_filterCallback;				// User-defined filter data for 'move' function
	physx::PxControllerFilterCallback* m_CCTFilterCallback;		// User-defined filter data for 'move' function

	std::vector<physx::PxRigidDynamic*> dynamicActors; 
	std::vector<physx::PxRigidStatic*> staticActors;

	std::vector<DrawableMesh*> testRenderObjects;
public:
	~Physics();

	physx::PxScene* getScene();
	physx::PxPhysics* getPhysics();

	void update(double dt);
	void draw();

	void initiatePhysX();
	void addDynamicActor(float3 position);
	void addStaticActor();

	physx::PxController* createCharacterController(float3 pos = float3(0,0,0));
	const physx::PxControllerFilters getControllerFilter() const; 
};