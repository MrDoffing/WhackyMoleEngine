#pragma once
#include "GameObject.h"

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

	std::vector<physx::PxRigidDynamic*> dynamicActors; 
	std::vector<physx::PxRigidStatic*> staticActors;

	std::vector<GameObject*> testRenderObjects;
public:
	~Physics();

	physx::PxScene* getScene();
	physx::PxPhysics* getPhysics();

	void update(double dt);

	void initiatePhysX();
	void addDynamicActor();
	void addStaticActor();
};