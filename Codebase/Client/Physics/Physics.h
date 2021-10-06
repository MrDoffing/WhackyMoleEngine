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
	physx::PxController* createCharacterController(float3 pos);
	void addDynamicActor(float3 position);
	void addStaticActor();
};