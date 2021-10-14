#include "pch.h"
#include "Physics.h"
#include "ErrorLogger.h"
#include "Profiler.h"

Physics::~Physics()
{
	m_pvdConnector.disconnect();

	m_controllerManager->release();	// also releases attached controllers. Has to be released before foundation and maybe something else.

	// Placeholder stuff
	m_placeHolderMaterial->release();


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
	m_pvdConnector.release();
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

	m_pvdConnector.updateImGui();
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
	{
		ErrorLogger::log("PxCreateFoundation failed!");
		return;
	}

	// Physics Visual Debugger (PVD)
	m_pvdConnector.init(*m_foundation);

	//Physics
	physx::PxTolerancesScale scale;
	scale.length = 100;        // typical length of an object
	scale.speed = 981;         // typical speed of an object, gravity*1s is a reasonable choice
	m_physicsBase = PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, scale, false, m_pvdConnector.getPvd());
	if (!m_physicsBase)
	{
		ErrorLogger::log("PxCreatePhysics failed!");
		return;
	}

	m_cooking = PxCreateCooking(PX_PHYSICS_VERSION, *m_foundation, physx::PxCookingParams(scale));
	if (!m_cooking)
	{
		ErrorLogger::log("PxCreateCooking failed!");
		return;
	}

	//maybe need to fix?
	//if (!PxInitExtensions(*physicsBase, mPvd))
	//	fatalError("PxInitExtensions failed!");

	//Scene
	physx::PxSceneDesc sceneDesc(m_physicsBase->getTolerancesScale());
	sceneDesc.gravity = physx::PxVec3(0.0f, -9.81f, 0.0f);
	m_cpuDispatcher = physx::PxDefaultCpuDispatcherCreate(std::thread::hardware_concurrency()); //Hur m�nga tr�dar?
	sceneDesc.cpuDispatcher = m_cpuDispatcher;
	sceneDesc.filterShader = physx::PxDefaultSimulationFilterShader;
	m_scene = m_physicsBase->createScene(sceneDesc);
	m_scene->setBounceThresholdVelocity(1.0f);
	
	// For character controller
	m_controllerManager = PxCreateControllerManager(*m_scene);
	m_filterData = NULL;
	m_filterCallback = NULL;
	m_CCTFilterCallback = NULL;

	// Placeholder stuff
	m_placeHolderMaterial = m_physicsBase->createMaterial(1.f, 1.f, 0.5f);

}

physx::PxController* Physics::createCharacterController(float3 pos)
{
	physx::PxCapsuleControllerDesc desc;
	// fill desc here
	desc.height = 0.3f;
	desc.radius = 0.1f;

	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(0.5f, 0.5f, 0.6f);
	desc.material = tempMat;
	desc.slopeLimit = 0.8f;
	desc.position = physx::PxExtendedVec3(pos.x, pos.y, pos.z);
	desc.stepOffset = 0.f;
	desc.contactOffset = 0.01f;
	desc.reportCallback = this;
	desc.behaviorCallback = this;
	desc.density = 10.f;
	desc.nonWalkableMode = physx::PxControllerNonWalkableMode::Enum::ePREVENT_CLIMBING_AND_FORCE_SLIDING;

	if (desc.isValid() != true)
	{
		ErrorLogger::logError("Character controller description was not valid");
		return NULL;
	}

	m_characterController = m_controllerManager->createController(desc);
	return m_characterController;
}

const physx::PxControllerFilters Physics::getControllerFilter() const
{
	return physx::PxControllerFilters(m_filterData, m_filterCallback, m_CCTFilterCallback);
}


void Physics::onShapeHit(const physx::PxControllerShapeHit& hit)
{
}

void Physics::onControllerHit(const physx::PxControllersHit& hit)
{
}

void Physics::onObstacleHit(const physx::PxControllerObstacleHit& hit)
{
}

physx::PxControllerBehaviorFlags Physics::getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags Physics::getBehaviorFlags(const physx::PxController& controller)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags Physics::getBehaviorFlags(const physx::PxObstacle& obstacle)
{
	return physx::PxControllerBehaviorFlags();
}



void Physics::addDynamicActor(float3 position)
{
	DrawableMesh* drawableMesh = new DrawableMesh();
	drawableMesh->load("sphere.fbx");
	drawableMesh->setScale(1.f);

	//Actor and geometry
	physx::PxVec3 pos(position.x, position.y, position.z);

	drawableMesh->setPosition(position);
	testRenderObjects.push_back(drawableMesh);

	physx::PxRigidDynamic* actor;
	dynamicActors.push_back(actor);
	dynamicActors.back() = m_physicsBase->createRigidDynamic(physx::PxTransform(pos));
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(0.5f, 0.5f, 0.6f);
	physx::PxShape* sphereGeo = m_physicsBase->createShape(physx::PxSphereGeometry(1.f), *tempMat, false);

	dynamicActors.back()->attachShape(*sphereGeo);
	physx::PxRigidBodyExt::updateMassAndInertia(*dynamicActors.back(), 10.0f);
	dynamicActors.back()->setName("A dynamic actor");
		//dynamicActors.back()->setName(std::to_string(dynamicActors.size()).c_str());
	m_scene->addActor(*dynamicActors.back());

	

}

void Physics::addStaticActor(float4 plane)
{
	physx::PxRigidStatic* actor;
	staticActors.push_back(actor);
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(0.5f, 0.5f, 0.9f);
	staticActors.back() = physx::PxCreatePlane(*m_physicsBase, physx::PxPlane(plane.x, plane.y, plane.z, plane.w), *tempMat);
	staticActors.back()->setName("A static actor");
	//staticActors.back()->setName(std::to_string(staticActors.size()).c_str());
	m_scene->addActor(*staticActors.back());
}

physx::PxRigidDynamic* Physics::generateTriangleMeshCollider(const std::vector<float3>& vertexData, float3 position, float3 scale)
{
	if (vertexData.size() == 0)
		return nullptr;

	Profiler::start("generateTriangleMeshCollider");
	//Set up triangleMesh data
	const	physx::PxU32 numVertices = (physx::PxU32)vertexData.size();
	const	physx::PxU32 numTriangles = (physx::PxU32)(vertexData.size() / 3);
	physx::PxU32* indices = new physx::PxU32[numVertices];
	for (int i = 0; i < (int)numVertices; i++)
	{
		indices[i] = i;
	}
	//Triangle mesh desc - Vertices
	physx::PxTriangleMeshDesc meshDesc;
	meshDesc.points.count = numVertices;
	meshDesc.points.stride = sizeof(physx::PxVec3);
	meshDesc.points.data = vertexData.data();
	//indices
	meshDesc.triangles.count = numTriangles;
	meshDesc.triangles.stride = 3 * sizeof(physx::PxU32);
	meshDesc.triangles.data = indices;

	//Real time cooking
	physx::PxTolerancesScale toleranceScale;
	physx::PxCookingParams params(toleranceScale);
	params.midphaseDesc = physx::PxMeshMidPhase::eBVH34;

	//Settings, dont know if we want these
	// disable mesh cleaning - perform mesh validation on development configurations
	//params.meshPreprocessParams |= physx::PxMeshPreprocessingFlag::eDISABLE_CLEAN_MESH;
	//// disable edge precompute, edges are set for each triangle, slows contact generation
	//params.meshPreprocessParams |= physx::PxMeshPreprocessingFlag::eDISABLE_ACTIVE_EDGES_PRECOMPUTE;
	m_cooking->setParams(params);
	bool res = m_cooking->validateTriangleMesh(meshDesc);

#ifdef _DEBUG
	// mesh should be validated before cooked without the mesh cleaning

	PX_ASSERT(res);
#endif

	Profiler::start("mesh cooking");
	physx::PxTriangleMesh* triangleMesh = m_cooking->createTriangleMesh(meshDesc, m_physicsBase->getPhysicsInsertionCallback());
	//m_triangleMeshes.push_back(triangleMesh); //Maybe we dont need to do this
	Profiler::stop();

	//Add actor

	physx::PxVec3 pos(position.x, position.y, position.z);
	physx::PxRigidDynamic* meshActor = m_physicsBase->createRigidDynamic(physx::PxTransform(pos));
	meshActor->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, true); //Triangles meshes must be kinematic

	//dynamicActors.push_back(meshActor);
	//physx::PxMaterial* tempMat = m_physicsBase->createMaterial(10.f, 10.f, 10.f);

	physx::PxTriangleMeshGeometry meshGeo(triangleMesh, physx::PxMeshScale(physx::PxVec3(scale.x, scale.y, scale.z)));
	physx::PxShape* meshShape = m_physicsBase->createShape(meshGeo, *m_placeHolderMaterial);
	meshShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, true); //Need to be a simulation shape

	meshActor->attachShape(*meshShape);
	meshActor->setName("A triangle mesh");
	//tempMat->release();

	m_scene->addActor(*meshActor);
	delete[]indices;

	Profiler::stop();
	return meshActor;
}
