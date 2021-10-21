#include "pch.h"
#include "Scene.h"
#include "MineralPlacer.h"

void Scene::addGameObject(std::shared_ptr<GameObject> obj)
{
	if (obj.get())
	{
		obj->link(this);
		// add to list
		m_gameObjects.push_back(obj);
		// add to class id list
		int cid = (int)obj->getClassID();
		if (cid != -1)
		{
			if (m_gameObjects_classIDReference.size() <= cid)
				m_gameObjects_classIDReference.resize((size_t)cid + 1);
			m_gameObjects_classIDReference[cid].push_back(obj);
		}
		else
			ErrorLogger::logWarning("(Scene::addGameObject) Failed adding gameobject to class reference list! ClassID was invalid!");
		// add to reference lists
		for (size_t i = 0; i < Taggable::NrOfTags; i++)
		{
			if (obj->hasTag((Taggable::Tag)i))
				m_gameObjects_tagReference[i].push_back(obj);
		}
	}
}

void Scene::removeGameObject(size_t idx)
{
	std::shared_ptr<GameObject> obj = m_gameObjects[idx];
	// remove from class reference list
	int cid = (int)obj->getClassID();
	if (cid != -1)
	{
		if (m_gameObjects_classIDReference.size() > cid)
		{
			for (int iClassRef = (int)m_gameObjects_classIDReference[cid].size() - 1; iClassRef >= 0; iClassRef--)
			{
				if (obj == m_gameObjects_classIDReference[cid][iClassRef])
				{
					m_gameObjects_classIDReference[cid].erase(m_gameObjects_classIDReference[cid].begin() + iClassRef);
					break;
				}
			}
		}
	}
	else
		ErrorLogger::logWarning("(Scene::removeGameObject) Failed removing object from class reference list! Has invalid ClassID!");
	// remove from reference lists
	for (size_t iTag = 0; iTag < Taggable::Tag::NrOfTags; iTag++)
	{
		if (obj->hasTag((Taggable::Tag)iTag))
		{
			for (int iRef = (int)m_gameObjects_tagReference[iTag].size() - 1; iRef >= 0; iRef--)
			{
				if (obj == m_gameObjects_tagReference[iTag][iRef])
				{
					m_gameObjects_tagReference[iTag].erase(m_gameObjects_tagReference[iTag].begin() + iRef);
					break;
				}
			}
		}
	}
	// remove from list
	m_gameObjects.erase(m_gameObjects.begin() + idx);
}

bool Scene::removeGameObject(std::shared_ptr<GameObject> obj)
{
	// find
	for (size_t iObj = 0; iObj < m_gameObjects.size(); iObj++)
	{
		if (obj == m_gameObjects[iObj])
		{
			removeGameObject(iObj);
			return true;
		}
	}
	return false; // didnt find object
}

std::shared_ptr<GameObject> Scene::getGameObject(InstanceID id)
{
	for (size_t i = 0; i < m_gameObjects.size(); i++)
	{
		if (m_gameObjects[i]->getID() == id)
			return m_gameObjects[i];
	}
	return std::shared_ptr<GameObject>();
}

const std::vector<std::shared_ptr<GameObject>>* Scene::getGameObjects() 
{
	return &m_gameObjects;
}

const std::vector<std::shared_ptr<GameObject>>* Scene::getGameObjects(Taggable::Tag tag)
{
	return &m_gameObjects_tagReference[tag];
}

void Scene::reset()
{
}

void Scene::init()
{
}

void Scene::cleanGameObjectList()
{
	for (int iObj = (int)m_gameObjects.size() - 1; iObj >= 0; iObj--)
	{
		if (m_gameObjects[iObj]->isMarkedForDeletion())
			removeGameObject(iObj);
	}
}

Scene::Scene()
{
	m_player.link(this);
	m_heldDynamite = nullptr;

	Physics* physics = Physics::get();
	m_sceneId = Physics::get()->createScene();
	Physics::get()->setActiveScene(m_sceneId);

	m_ground = physics->getPhysicsBase()->createRigidStatic(physx::PxTransform(0.0f, 0.0f, 0.0f));
	m_ground->attachShape(*physics->createPlane(float4(0.0f, 1.0f, 0.0f, 0.0f), float3(0.5f, 0.5f, 0.9f)));
	m_ground->setName("Ground");
	m_ground->userData = nullptr;
	physics->addActor(m_ground);

	m_obj.move(float3(-1, 0, 1));
	m_obj.setScale(2.f);
	m_obj.load("Mineral1.fbx");

	m_player.initialize();
	m_player.setPosition(float3(0, 1, -1));
	m_player.setScale(0.25f);
	m_player.load("sphere.fbx");

	//Mesh collider test
	std::shared_ptr<Mesh> mesh;
	mesh = m_obj.getMesh();
	std::vector<float3> data = mesh->getVertexPositions();
	physics->generateTriangleMeshCollider(data, m_obj.getPosition(), m_obj.getScale());

	//Mineral* temp = new Mineral();
	//temp->initActor(m_physics.getPhysics(), m_physics.getScene());
	//m_minerals.push_back(temp);

	//Temp enemey
	//EnemyPlayer temp(15, float3(2.f, 1.0f, 0.f), float3(0.0f, 0.0f, 0.0f), float3(0.f, 0.f, 0.f), float3(0.f, 0.f, 1.f));
	//temp.initActor(m_physics.getPhysics(), m_physics.getScene());
	//m_enemyDummies.push_back(temp);

	int size = 130;
	float scale = 20.f;
	int nrOfPlayers = 8;
	unsigned int seed = rand();

	m_mc.init(size, size, size, scale);
	m_mc.generateData_testCave(nrOfPlayers, seed);
	m_mc.runAllMarchingCubes();

	if (m_EnableTerrainCollision)
		m_mc.setTriangleMeshes(*physics); // Does work now, but tanks performance

	m_lights.resize(100);
	for (size_t i = 0; i < m_lights.size(); i++)
	{
		float maxBound = scale * 0.9f;
		m_lights[i].setPosition(float3(RandomFloat(-1, maxBound), RandomFloat(-0.5f, maxBound), RandomFloat(-1, maxBound)));
		m_lights[i].setRadius(RandomFloat(5, 10));
		float3 color = float3(RandomFloat(), RandomFloat(), RandomFloat());
		color.Normalize();
		m_lights[i].setDiffuseColor(color);
		m_lights[i].setSpecularColor(color * 0.5f);
	}


	// Set how many banks we are planning on having here,
// For example based on amount of players.
// For now we only create one and place it outside of the terrain for testing reasons
	m_banks.resize(nrOfPlayers);
	float tempPosition = 0;
	for (size_t i = 0; i < m_banks.size(); i++)
	{
		// TODO: fetch a position from the marching cube algorithm
		// TODO: verify if the position is already taken by a player or another bank
		tempPosition -= 1;
		m_banks[i].setPosition(float3(0, 0, tempPosition));
		m_banks[i].setScale(1.0f);
		m_banks[i].load("Bank.fbx");
		physics->generateTriangleMeshCollider(m_banks[i].getMesh()->getVertexPositions(), m_banks[i].getPosition(), m_banks[i].getScale());
	}

	
	int nrOfMinerals = 500;
	std::vector<std::shared_ptr<Mineral>> tempMinerals(nrOfMinerals);
	for (int i = 0; i < nrOfMinerals; i++)
	{
		tempMinerals[i] = createGameObject<Mineral>();
	}
	MineralPlacer::placeMinerals(m_mc, nrOfMinerals, tempMinerals);

}

Scene::~Scene()
{
	Physics::get()->setActiveScene(m_sceneId);
	Physics::get()->destroyScene(m_sceneId);
}
