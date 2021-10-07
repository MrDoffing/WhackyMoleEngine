#pragma once

#include "DrawableMesh.h"

class Physics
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
	void addStaticActor(float4 plane);
};