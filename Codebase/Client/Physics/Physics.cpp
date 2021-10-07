#include "pch.h"
#include "Physics.h"
#include "ErrorLogger.h"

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

	m_cpuDispatcher->release();
	m_scene->release();
	m_cooking->release();
	m_physicsBase->release();
	m_foundation->release();

	for (unsigned int i = 0; i < testRenderObjects.size(); i++)
		delete testRenderObjects[i];
}

physx::PxScene* Physics::getScene()
{
	return m_scene;
}

physx::PxPhysics* Physics::getPhysics()
{
	return m_physicsBase;
}

void Physics::update(double dt)
{
	m_scene->simulate((physx::PxReal)dt);
	m_scene->fetchResults(true);

	for (unsigned int i = 0; i < testRenderObjects.size(); i++)
	{
		physx::PxVec3 pos = dynamicActors[i]->getGlobalPose().p;
		float3 renderPos = float3(pos.x, pos.y, pos.z);
		testRenderObjects[i]->setPosition(renderPos);
	}
}

void Physics::draw()
{
	for (unsigned int i = 0; i < testRenderObjects.size(); i++)
		testRenderObjects[i]->draw();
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
	m_cpuDispatcher = physx::PxDefaultCpuDispatcherCreate(std::thread::hardware_concurrency()); //Hur många trådar?
	sceneDesc.cpuDispatcher = m_cpuDispatcher;
	sceneDesc.filterShader = physx::PxDefaultSimulationFilterShader;
	m_scene = m_physicsBase->createScene(sceneDesc);

}

void Physics::addDynamicActor(float3 position)
{
	DrawableMesh* drawableMesh = new DrawableMesh();
	drawableMesh->load("sphere.fbx");
	drawableMesh->setScale(0.1f);

	//Actor and geometry
	physx::PxVec3 pos(position.x, position.y, position.z);

	drawableMesh->setPosition(position);
	testRenderObjects.push_back(drawableMesh);

	physx::PxRigidDynamic* actor;
	dynamicActors.push_back(actor);
	dynamicActors.back() = m_physicsBase->createRigidDynamic(physx::PxTransform(pos));
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereGeo = m_physicsBase->createShape(physx::PxSphereGeometry(0.1f), *tempMat, false);

	dynamicActors.back()->attachShape(*sphereGeo);
	physx::PxRigidBodyExt::updateMassAndInertia(*dynamicActors.back(), 10.0f);
	m_scene->addActor(*dynamicActors.back());

}

void Physics::addStaticActor(float4 plane)
{
	physx::PxRigidStatic* actor;
	staticActors.push_back(actor);
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(0.5f, 0.5f, 0.6f);
	staticActors.back() = physx::PxCreatePlane(*m_physicsBase, physx::PxPlane(plane.x, plane.y, plane.z, plane.w), *tempMat);
	m_scene->addActor(*staticActors.back());
	staticActors.back() = physx::PxCreatePlane(*m_physicsBase, physx::PxPlane(1, 0, 0, 5), *tempMat);
	m_scene->addActor(*staticActors.back());
	staticActors.back() = physx::PxCreatePlane(*m_physicsBase, physx::PxPlane(-1, 0, 0, 5), *tempMat);
	m_scene->addActor(*staticActors.back());
	staticActors.back() = physx::PxCreatePlane(*m_physicsBase, physx::PxPlane(0, 0, 1, 5), *tempMat);
	m_scene->addActor(*staticActors.back());
	staticActors.back() = physx::PxCreatePlane(*m_physicsBase, physx::PxPlane(0, 0, -1, 5), *tempMat);
	m_scene->addActor(*staticActors.back());
}
