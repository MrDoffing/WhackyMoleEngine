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

	std::vector<physx::PxRigidDynamic*> dynamicActors; 
	std::vector<physx::PxRigidStatic*> staticActors;

	std::vector<DrawableMesh*> testRenderObjects;
	std::vector<physx::PxTriangleMesh*> m_triangleMeshes; //Maybe should be map instead?
public:
	~Physics();

	physx::PxScene* getScene();
	physx::PxPhysics* getPhysics();

	void update(double dt);
	void draw();

	void initiatePhysX();
	void addDynamicActor(float3 position);
	void addStaticActor();
	void generateTriangleMeshCollider(std::vector<float3> &vertexData, float3 position, float3 scale);
	
};