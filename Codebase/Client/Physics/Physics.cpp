#include "pch.h"
#include "Physics.h"
#include "ErrorLogger.h"

Physics::Physics()
{
	//initiatePhysX();
}

Physics::~Physics()
{
	for (auto a : dynamicActors)
	{
		m_scene->removeActor(*a);
		a->release();
	}
	for (auto a : staticActors)
	{
		m_scene->removeActor(*a);
		a->release();
	}

	CpuDispatcher->release();
	m_scene->release();
	m_cooking->release();
	m_physicsBase->release();
	m_foundation->release();
}

physx::PxScene* Physics::getScene()
{
	return m_scene;
}

void Physics::initiatePhysX()
{
	//Foundation
	m_foundation = PxCreateFoundation(PX_PHYSICS_VERSION, m_defaultAllocatorCallback, m_defaultErrorCallback);
	if (!m_foundation)
		ErrorLogger::log("PxCreateFoundation failed!");

	//Physics
	physx::PxTolerancesScale scale;
	scale.length = 100;        // typical length of an object
	scale.speed = 981;         // typical speed of an object, gravity*1s is a reasonable choice
	m_physicsBase = PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, scale);
	if (!m_physicsBase)
		ErrorLogger::log("PxCreatePhysics failed!");

	m_cooking = PxCreateCooking(PX_PHYSICS_VERSION, *m_foundation, physx::PxCookingParams(scale));
	if (!m_cooking)
		ErrorLogger::log("PxCreateCooking failed!");

	//maybe need to fix?
	//if (!PxInitExtensions(*physicsBase, mPvd))
	//	fatalError("PxInitExtensions failed!");

	//Scene
	physx::PxSceneDesc sceneDesc(m_physicsBase->getTolerancesScale());
	sceneDesc.gravity = physx::PxVec3(0.0f, -9.81f, 0.0f);
	CpuDispatcher = physx::PxDefaultCpuDispatcherCreate(2); //Hur många trådar?
	sceneDesc.cpuDispatcher = CpuDispatcher;
	sceneDesc.filterShader = physx::PxDefaultSimulationFilterShader;
	m_scene = m_physicsBase->createScene(sceneDesc);
	
}

void Physics::addDynamicActor()
{
	//Actor and geometry
	physx::PxVec3 pos;
	float3 position = float3(0.0f, 0.0f, 0.0f);
	pos.x = position.x;
	pos.y = position.y;
	pos.z = position.z;

	physx::PxRigidDynamic* actor;
	dynamicActors.push_back(actor);
	dynamicActors.back() = m_physicsBase->createRigidDynamic(physx::PxTransform(pos));
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereGeo = m_physicsBase->createShape(physx::PxSphereGeometry(1.0f), *tempMat, false);

	dynamicActors.back()->attachShape(*sphereGeo);
	physx::PxRigidBodyExt::updateMassAndInertia(*dynamicActors.back(), 10.0f);
	m_scene->addActor(*dynamicActors.back());
	
}

void Physics::addStaticActor()
{
	physx::PxRigidStatic* actor;
	staticActors.push_back(actor);
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(0.5f, 0.5f, 0.6f);
	staticActors.back() = physx::PxCreatePlane(*m_physicsBase, physx::PxPlane(0, 1, 0, 0), *tempMat);
	m_scene->addActor(*staticActors.back());
	
}
