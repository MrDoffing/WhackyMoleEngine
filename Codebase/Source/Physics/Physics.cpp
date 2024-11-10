#include "pch.h"
#include "Physics.h"
#include "ErrorLogger.h"
#include "Profiler.h"

Physics Physics::m_this;

// Filter experiment (taken from https://nvidia-omniverse.github.io/PhysX/physx/5.1.0/docs/RigidBodyCollision.html. 
physx::PxFilterFlags CustomFilterShader(
	physx::PxFilterObjectAttributes attributes0, physx::PxFilterData filterData0,
	physx::PxFilterObjectAttributes attributes1, physx::PxFilterData filterData1,
	physx::PxPairFlags& pairFlags, const void* constantBlock, physx::PxU32 constantBlockSize)
{
	// let triggers through
	if (physx::PxFilterObjectIsTrigger(attributes0) || physx::PxFilterObjectIsTrigger(attributes1))
	{
		pairFlags = physx::PxPairFlag::eTRIGGER_DEFAULT;
	}
	else {
		// generate contacts for all that were not filtered above
		pairFlags = physx::PxPairFlag::eCONTACT_DEFAULT;
	}

	if (filterData0.word0 & filterData1.word0 ||
		filterData0.word1 & filterData1.word1 ||
		filterData0.word2 & filterData1.word2 ||
		filterData0.word3 & filterData1.word3) {
		pairFlags |= physx::PxPairFlag::eNOTIFY_TOUCH_FOUND; // Call contact/trigger callbacks
		return physx::PxFilterFlag::eDEFAULT;
	}
	else
		return physx::PxFilterFlag::eSUPPRESS;
}


Physics::Physics()
{
	double m_time = 0.0;
	m_activeSceneId = -1;

	//Foundation
	m_foundation = PxCreateFoundation(PX_PHYSICS_VERSION, m_defaultAllocatorCallback, m_defaultErrorCallback);
	if (!m_foundation)
	{
		ErrorLogger::logError("(Physics) PxCreateFoundation failed!");
		return;
	}

	// Physics Visual Debugger (PVD)
	m_pvdConnector.init(*m_foundation);

	//Physics
	physx::PxTolerancesScale scale;
	scale.length = 0.5f;        // typical length of an object
	scale.speed = 9.81f;         // typical speed of an object, gravity*1s is a reasonable choice
	m_physicsBase = PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, scale, false, m_pvdConnector.getPvd());
	if (!m_physicsBase)
	{
		ErrorLogger::logError("(Physics) PxCreatePhysics failed!");
		return;
	}

	m_cooking = PxCreateCooking(PX_PHYSICS_VERSION, *m_foundation, physx::PxCookingParams(scale));
	if (!m_cooking)
	{
		ErrorLogger::logError("(Physics) PxCreateCooking failed!");
		return;
	}

	m_cpuDispatcher = physx::PxDefaultCpuDispatcherCreate(std::thread::hardware_concurrency());

	// Placeholder stuff
	m_placeHolderMaterial = m_physicsBase->createMaterial(1.f, 1.f, 0.5f);
}

Physics::~Physics()
{
	m_pvdConnector.disconnect();

	// Placeholder stuff
	m_placeHolderMaterial->release();

	m_cooking->release();
	m_cpuDispatcher->release();

	for (unsigned int i = 0; i < m_controlManagers.size(); i++)
	{
		if (m_controlManagers[i] != nullptr)
			m_controlManagers[i]->release();
	}

	for (unsigned int i = 0; i < m_scenes.size(); i++)
	{
		if (m_scenes[i] != nullptr)
			m_scenes[i]->release();
	}

	m_physicsBase->release();
	m_pvdConnector.release();
	m_foundation->release();
}

Physics* Physics::get()
{
	return &m_this;
}

physx::PxPhysics* Physics::getPhysicsBase()
{
	return m_physicsBase;
}





std::shared_ptr<SceneID> Physics::createScene(float3 gravity)
{
	std::shared_ptr<SceneID> sceneId = std::make_shared<SceneID>();
	sceneId->id = (int)m_scenes.size();
	for (int i = 0; i < m_scenes.size(); i++)
	{
		if (m_scenes[i] == nullptr)
		{
			sceneId->id = i;
			break;
		}
	}

	physx::PxSceneDesc sceneDesc(m_physicsBase->getTolerancesScale());
	sceneDesc.gravity = physx::PxVec3(gravity.x, gravity.y, gravity.z);
	sceneDesc.cpuDispatcher = m_cpuDispatcher;
	sceneDesc.filterShader = CustomFilterShader; // physx::PxDefaultSimulationFilterShader;
	sceneDesc.bounceThresholdVelocity = 1.0f;
	sceneDesc.simulationEventCallback = this;
	physx::PxScene* scene = m_physicsBase->createScene(sceneDesc);

	if (scene == nullptr)
		sceneId->id = -1;
	else
	{
		int id = sceneId->id;
		scene->userData = &id;

		if (id == m_scenes.size())
		{
			m_scenes.push_back(scene);
			m_controlManagers.push_back(nullptr);
			m_sceneIds.push_back(sceneId);
		}
		else
		{
			m_scenes[id] = scene;
			m_controlManagers[id] = (nullptr);
			m_sceneIds[id] = sceneId;
		}
	}

	return sceneId;
}

void Physics::setActiveScene(std::shared_ptr<SceneID> sceneId)
{
	int id = sceneId->getID();

	if (id == -1)
		ErrorLogger::logWarning("(Physics) Invalid ID used for setting active scene");
	else
		m_activeSceneId = id;
}

// This function sets the active scene to nothing, essentially deselecting the
// currently selected scene.
void Physics::setActiveScene()
{
	m_activeSceneId = -1;
}

physx::PxScene* Physics::getScene(std::shared_ptr<SceneID> sceneId)
{
	physx::PxScene* scene = nullptr;
	int id = sceneId->getID();

	if (id != -1)
		scene = m_scenes[id];

	return scene;
}

// Gets the currently selected scene
physx::PxScene* Physics::getScene()
{
	physx::PxScene* scene = nullptr;

	if (m_activeSceneId != -1)
		scene = m_scenes[m_activeSceneId];

	return scene;
}

void Physics::destroyScene(std::shared_ptr<SceneID> sceneId)
{
	int id = sceneId->getID();

	if (id == -1)
		ErrorLogger::logWarning("(Physics) Invalid ID used for destroying scene");
	else
	{
		if (m_controlManagers[id] != nullptr)
		{
			m_controlManagers[id]->release();	// also releases attached controllers.
			m_controlManagers[id] = nullptr;
		}
		m_scenes[id]->release();				// Scene also releases all actors in it.
		m_scenes[id] = nullptr;
		m_sceneIds[id]->id = -1;

		if (id == m_scenes.size() - 1)
		{
			m_sceneIds.pop_back();
			m_scenes.pop_back();
			m_controlManagers.pop_back();
		}

		if (id == m_activeSceneId)
			m_activeSceneId = -1;
	}
}





void Physics::update(double dt)
{

	double physicsRate = 1.0 / 60.0;

	if (dt > 1.0 / 30.0)
		physicsRate = min(dt, 0.2);

	if (m_activeSceneId != -1)
	{
		// Recomended way of doing the simulation according to the documentation because
		// it prevents big sudden jumps and jittery movements due to small and large dt.
		m_time += dt;

		while (m_time >= physicsRate)
		{
			m_time -= physicsRate;
			m_scenes[m_activeSceneId]->simulate((physx::PxReal)(physicsRate));
			m_scenes[m_activeSceneId]->fetchResults(true);
		}
	}
}

void Physics::updatePvdInterface()
{
#if DEV_MODE
	m_pvdConnector.updateImGui();
#endif
}

void Physics::addActor(physx::PxActor* actor)
{
	if (m_activeSceneId == -1)
		ErrorLogger::logWarning("(Physics) Can't add actor, no scene selected");
	else
		m_scenes[m_activeSceneId]->addActor(*actor);
}

void Physics::removeActor(physx::PxActor* actor)
{
	if (actor != nullptr)
	{
		physx::PxScene* scene = actor->getScene();
		if (scene != nullptr)
			scene->removeActor(*actor);
	}
}





physx::PxShape* Physics::createSphere(float radius, float3 material)
{
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(material.x, material.y, Clamp<float>(material.z, 0, 1));
	physx::PxShape* shape = m_physicsBase->createShape(physx::PxSphereGeometry(radius), *tempMat);
	tempMat->release();

	return shape;
}

physx::PxShape* Physics::createCapsule(float radius, float halfHight, float3 material)
{
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(material.x, material.y, Clamp<float>(material.z, 0, 1));
	physx::PxShape* shape = m_physicsBase->createShape(physx::PxCapsuleGeometry(radius, halfHight), *tempMat);
	tempMat->release();

	return shape;
}

physx::PxShape* Physics::createBox(float3 halfWidths, float3 material)
{
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(material.x, material.y, Clamp<float>(material.z, 0, 1));
	physx::PxShape* shape = m_physicsBase->createShape(physx::PxBoxGeometry(halfWidths.x, halfWidths.y, halfWidths.z), *tempMat);
	tempMat->release();

	return shape;
}

physx::PxShape* Physics::createPlane(float4 planeDef, float3 material)
{
	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(material.x, material.y, Clamp<float>(material.z, 0, 1));
	physx::PxShape* shape = m_physicsBase->createShape(physx::PxPlaneGeometry(), *tempMat);
	physx::PxTransform transform = physx::PxTransformFromPlaneEquation(physx::PxPlane(planeDef.x, planeDef.y, planeDef.z, planeDef.w));
	shape->setLocalPose(transform);
	tempMat->release();

	return shape;
}

physx::PxShape* Physics::createTriangulatedShape(const std::vector<float3>& vertexData, float3 material, float3 scale)
{
	if (vertexData.size() == 0)
		return nullptr;

	physx::PxU32 numVertices = (physx::PxU32)vertexData.size();
	physx::PxU32 numTriangles = (physx::PxU32)(vertexData.size() / 3);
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
	m_cooking->setParams(params);

#ifdef _DEBUG
	// mesh should be validated before cooked without the mesh cleaning
	bool res = m_cooking->validateTriangleMesh(meshDesc);
	PX_ASSERT(res);
#endif

	physx::PxTriangleMesh* triangleMesh = m_cooking->createTriangleMesh(meshDesc, m_physicsBase->getPhysicsInsertionCallback());
	physx::PxTriangleMeshGeometry meshGeo(triangleMesh, physx::PxMeshScale(physx::PxVec3(scale.x, scale.y, scale.z)));

	physx::PxMaterial* tempMat = m_physicsBase->createMaterial(material.x, material.y, Clamp<float>(material.z, 0, 1));
	physx::PxShape* meshShape = m_physicsBase->createShape(meshGeo, *tempMat, true);
	meshShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, true); //Need to be a simulation shape
	tempMat->release();

	delete[] indices;

	return meshShape;
}

physx::PxRigidDynamic* Physics::generateTriangleMeshCollider(const std::vector<float3>& vertexData, float3 position, float3 scale, float3 material)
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
	Profiler::stop();

	//Add actor

	physx::PxVec3 pos(position.x, position.y, position.z);

	physx::PxRigidDynamic* meshActor = m_physicsBase->createRigidDynamic(physx::PxTransform(pos));
	meshActor->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, true); //Triangles meshes must be kinematic

	physx::PxMaterial* mat = m_physicsBase->createMaterial(material.x, material.y, Clamp<float>(material.z, 0, 1));
	physx::PxTriangleMeshGeometry meshGeo(triangleMesh, physx::PxMeshScale(physx::PxVec3(scale.x, scale.y, scale.z)));
	physx::PxShape* meshShape = m_physicsBase->createShape(meshGeo, *mat);
	meshShape->setSimulationFilterData(physx::PxFilterData(FilterGroups::ALL - FilterGroups::GROUP7, 0, 0, 0));
	meshShape->setQueryFilterData(physx::PxFilterData(FilterGroups::ALL, 0, 0, 0));
	mat->release();
	// These flags are on by dafault
	//meshShape->setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, true);	// Needed for simulation with bombs and other dynamic shapes
	//meshShape->setFlag(physx::PxShapeFlag::eSCENE_QUERY_SHAPE, true); // Needed for character controller interaction

	meshActor->attachShape(*meshShape);
	meshShape->release();
	meshActor->setName("TriangleMesh");
	meshActor->userData = nullptr;
	m_scenes[m_activeSceneId]->addActor(*meshActor);

	delete[]indices;

	Profiler::stop();
	return meshActor;
}

physx::PxController* Physics::createCharacterController(physx::PxUserControllerHitReport* hit, physx::PxControllerBehaviorCallback* behavior, float3 pos)
{
	physx::PxController* controller = nullptr;

	if (m_activeSceneId != -1)
	{
		int id = m_activeSceneId;

		if (m_controlManagers[id] == nullptr)
			m_controlManagers[id] = PxCreateControllerManager(*m_scenes[id]);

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
		desc.reportCallback = hit;
		desc.behaviorCallback = behavior;
		desc.density = 10.f;
		desc.nonWalkableMode = physx::PxControllerNonWalkableMode::Enum::ePREVENT_CLIMBING_AND_FORCE_SLIDING;

		if (desc.isValid() != true)
		{
			ErrorLogger::logError("(Physics) Character controller description was not valid");
			return NULL;
		}

		controller = m_controlManagers[id]->createController(desc);
		controller->getActor()->userData = nullptr;
	}

	return controller;
}

void Physics::onContact(const physx::PxContactPairHeader& pairHeader, const physx::PxContactPair* pairs, physx::PxU32 nbPairs)
{
	/*
	This doesnt work correctly as it triggers too early.
	It looks like it triggers when two objects gets close too each other but not when touching.
	Need to investigate behaviour but dont know where to start.
	Note: onTrigger version of this works as expected.
	*/
	//GameObject* object1 = static_cast<GameObject*>(pairHeader.actors[0]->userData);
	//GameObject* object2 = static_cast<GameObject*>(pairHeader.actors[1]->userData);
	//for (size_t i = 0; i < nbPairs; i++)
	//{
	//	const physx::PxContactPair& cp = pairs[i];
	//	if (cp.events & physx::PxPairFlag::eNOTIFY_TOUCH_FOUND) {
	//		if (object1 != nullptr) {
	//			object1->onCollision(object2);
	//		}
	//		if (object2 != nullptr) {
	//			object2->onCollision(object1);
	//		}
	//	}
	//}
}

void Physics::onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count)
{
	for (size_t i = 0; i < count; i++)
	{
		const physx::PxTriggerPair& tp = pairs[i];
		GameObject* object1 = static_cast<GameObject*>(tp.triggerActor->userData);
		GameObject* object2 = static_cast<GameObject*>(tp.otherActor->userData);
		if (tp.status & physx::PxPairFlag::eNOTIFY_TOUCH_FOUND) {
			if (object1 != nullptr) {
				object1->onCollision(object2);
			}
			if (object2 != nullptr) {
				object2->onCollision(object1);
			}
		}
	}
}
