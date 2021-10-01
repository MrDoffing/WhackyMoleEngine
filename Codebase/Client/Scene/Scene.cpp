#include "pch.h"
#include "Scene.h"
#include <ThreadPool\ThreadPool.h>
void Scene::reset()
{
}

void Scene::init()
{
}

Scene::Scene()
{
	m_obj.move(float3(-1, 0, 1));
	m_obj.setScale(0.001f);
	m_obj.load("Dumbell.fbx");

	m_player.move(float3(0.f, 0.f, 0.2f));
	m_player.setScale(0.25f);
	m_player.load("sphere.fbx");


	//PhysX bas test
	//Foundation
	physx::PxDefaultErrorCallback defaultErrorCallback;
	physx::PxDefaultAllocator defaultAllocatorCallback;
	physx::PxFoundation* foundation = PxCreateFoundation(PX_PHYSICS_VERSION, defaultAllocatorCallback, defaultErrorCallback);

	//Physics
	physx::PxTolerancesScale scale;
	scale.length = 100;        // typical length of an object
	scale.speed = 981;         // typical speed of an object, gravity*1s is a reasonable choice
	physx::PxPhysics* physicsBase = PxCreatePhysics(PX_PHYSICS_VERSION, *foundation, scale);

	//Scene
	physx::PxScene* scene;
	physx::PxSceneDesc sceneDesc(physicsBase->getTolerancesScale());
	sceneDesc.gravity = physx::PxVec3(0.0f, -9.81f, 0.0f);
	scene = physicsBase->createScene(sceneDesc);

	//Actor and geometry
	physx::PxVec3 pos;
	float3 position = m_player.getPosition();
	pos.x = position.x;
	pos.y = position.y;
	pos.z = position.z;

	physx::PxRigidDynamic* sphereActor = physicsBase->createRigidDynamic(physx::PxTransform(pos));
	physx::PxMaterial* tempMat = physicsBase->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereGeo = physx::PxRigidActorExt::createExclusiveShape(*sphereActor, physx::PxSphereGeometry(0.5), *tempMat);
	sphereActor->attachShape(*sphereGeo);
	physx::PxRigidBodyExt::updateMassAndInertia(*sphereActor, 10.0f);
	scene->addActor(*sphereActor);

	physx::PxRigidStatic* groundPlane = physx::PxCreatePlane(*physicsBase, physx::PxPlane(0, 1, 0, 0), *tempMat);
	scene->addActor(*groundPlane);
	//------------------------------------------------------------------------------------------------------------------

	int size = 250;
	m_mc.generateData_testCave(size, size, size);
	m_mc.initCubes();
	m_mc.runAllMarchingCubes();
	m_mc.setScale(5);
	m_mc.move(float3(-0.3f, 0, 1));

	m_lights.resize(100);
	for (size_t i = 0; i < m_lights.size(); i++)
	{
		m_lights[i].setPosition(float3(RandomFloat(-1, 2), RandomFloat(-0.5f, 1.f), RandomFloat(-1, 2)));
		m_lights[i].setRadius(RandomFloat(1, 2));
		float3 color = float3(RandomFloat(), RandomFloat(), RandomFloat());
		color.Normalize();
		m_lights[i].setDiffuseColor(color);
		m_lights[i].setSpecularColor(color * 0.5f);
	}

	m_slicer.setAnimationPoints(m_mc.getPosition() - float3(0.05f, 0, 0.05f), m_mc.getPosition() + float3(1, 0, 1), 0.6f);
	m_slicer.m_object.load("Cheese_slicer.fbx");
	
	m_slicer.m_object.setScale(0.13f);
	m_slicer.m_object.rotateX(-3.14f/2*1.3f);
	m_slicer.m_object.rotateY(3.14f/4.f);
}
