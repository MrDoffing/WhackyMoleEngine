#include "pch.h"
#include "Scene.h"
#include "MineralPlacer.h"
#include "TextureRepository.h"
#include "AnimationRepository.h"
#include "ImpenetrableBox.h"
#include "Mineral.h"
#include "Worm.h"

void Scene::addGameObject(std::shared_ptr<GameObject> obj)
{
	if (obj.get())
	{
		obj->link(this);
		// add to list
		m_gameObjects->push_back(obj);
		// add to class id list
		int cid = (int)obj->getClassID();
		if (cid != -1)
		{
			if (m_gameObjects_classIDReference.size() <= cid)
				resizeClassIDList((size_t)cid + 1);

			m_gameObjects_classIDReference[cid]->push_back(obj);
		}
		else
			ErrorLogger::logWarning("(Scene::addGameObject) Failed adding gameobject to class reference list! ClassID was invalid!");
		// add to reference lists
		for (size_t i = 0; i < Taggable::NrOfTags; i++)
		{
			if (obj->hasTag((Taggable::Tag)i))
				m_gameObjects_tagReference[i]->push_back(obj);
		}

		obj->onInitilization();
	}
}

void Scene::removeGameObject(size_t idx)
{
	std::shared_ptr<GameObject> obj = m_gameObjects->at(idx);
	// unlink from scene
	obj->onDestruction();
	obj->unlink();
	// remove from class reference list
	int cid = (int)obj->getClassID();
	if (cid != -1)
	{
		if (m_gameObjects_classIDReference.size() > cid)
		{
			for (int iClassRef = (int)m_gameObjects_classIDReference[cid]->size() - 1; iClassRef >= 0; iClassRef--)
			{
				if (obj == m_gameObjects_classIDReference[cid]->at(iClassRef))
				{
					m_gameObjects_classIDReference[cid]->erase(m_gameObjects_classIDReference[cid]->begin() + iClassRef);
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
			for (int iRef = (int)m_gameObjects_tagReference[iTag]->size() - 1; iRef >= 0; iRef--)
			{
				if (obj == m_gameObjects_tagReference[iTag]->at(iRef))
				{
					m_gameObjects_tagReference[iTag]->erase(m_gameObjects_tagReference[iTag]->begin() + iRef);
					break;
				}
			}
		}
	}
	// remove from list
	m_gameObjects->erase(m_gameObjects->begin() + idx);
}

void Scene::resizeClassIDList(size_t size)
{
	m_gameObjects_classIDReference.resize(size);
	for (size_t i = 0; i < m_gameObjects_classIDReference.size(); i++)
	{
		if (m_gameObjects_classIDReference[i].get() == nullptr)
			m_gameObjects_classIDReference[i] = std::make_shared<std::vector<std::shared_ptr<GameObject>>>();
	}
}

void Scene::preloadMeshes()
{
	MeshRepository::getInstance()->get("pickaxe_gold.fbx");
	MeshRepository::getInstance()->get("grapplinghook_gold.fbx");
	MeshRepository::getInstance()->get("grapplinghook.fbx");
	MeshRepository::getInstance()->get("Bomb.fbx");
	MeshRepository::getInstance()->get("Bomb_fuse.fbx");
	MeshRepository::getInstance()->get("bomb_cluster.fbx");
	MeshRepository::getInstance()->get("Bag.fbx");
	MeshRepository::getInstance()->get("Particle1.fbx");
	std::vector<std::vector<std::string>> mineralSets = {
		{"Mineral_type0_0.fbx","Mineral_type0_1.fbx", "Mineral_type0_2.fbx"},
		{"Mineral_type1_0.fbx","Mineral_type1_1.fbx", "Mineral_type1_2.fbx"},
		{"Mineral_type2_0.fbx","Mineral_type2_1.fbx", "Mineral_type2_2.fbx"},
		{"Mineral_type3_0.fbx","Mineral_type3_1.fbx", "Mineral_type3_2.fbx"}
	};
	for (size_t iSet = 0; iSet < mineralSets.size(); iSet++)
		for (size_t iMineral = 0; iMineral < mineralSets[iSet].size(); iMineral++)
			MeshRepository::getInstance()->get(mineralSets[iSet][iMineral]);
	std::vector<std::string> mineralParticles = {
		"Mineral_type0_particle.fbx",
		"Mineral_type1_particle.fbx" ,
		"Mineral_type2_particle.fbx" ,
		"Mineral_type3_particle.fbx"
	};
	for (size_t i = 0; i < mineralParticles.size(); i++)
		MeshRepository::getInstance()->get(mineralParticles[i]);
	MeshRepository::getInstance()->get("Mineral1.fbx");
	MeshRepository::getInstance()->get("Mineral2.fbx");
	MeshRepository::getInstance()->get("Bank.fbx");
	MeshRepository::getInstance()->get("BankSpotlight.fbx");
	MeshRepository::getInstance()->get("Pickaxe.fbx");
	MeshRepository::getInstance()->get("Geode_shell_0.fbx");
	MeshRepository::getInstance()->get("Geode_shell_1.fbx");
	MeshRepository::getInstance()->get("Geode_shell_2.fbx");
	MeshRepository::getInstance()->get("Geode_mineral_0.fbx");
	MeshRepository::getInstance()->get("Pickaxe.fbx");
	MeshRepository::getInstance()->get("chain.fbx");

	MeshRepository::getInstance()->get("powerup_cluster.fbx");
	MeshRepository::getInstance()->get("powerup_infGrapple.fbx");
	MeshRepository::getInstance()->get("powerup_quickpick.fbx");
	MeshRepository::getInstance()->get("inventory_bag_0.fbx");
	MeshRepository::getInstance()->get("inventory_bag_1.fbx");
	MeshRepository::getInstance()->get("inventory_bag_2.fbx");

	MeshRepository::getInstance()->get("centipede_head.fbx");
	MeshRepository::getInstance()->get("centipede_body.fbx");
	MeshRepository::getInstance()->get("centipede_tail.fbx");
	MeshRepository::getInstance()->get("centipede_leg.fbx");
	MeshRepository::getInstance()->get("centipede_claw.fbx");
	MeshRepository::getInstance()->get("bugHead.fbx");

	TextureRepository::getInstance()->get("mine-wagon.png");

}

std::shared_ptr<GameObject> Scene::createObjectFromNetworkClass(NetworkObjectIdentifier::NetworkClass networkClass)
{
	std::shared_ptr<GameObject> obj;
	switch (networkClass)
	{
	case NetworkObjectIdentifier::NOT_Worm:
		obj = std::make_shared<Worm>();
		break;
	}
	return obj;
}

void Scene::onMessage(int type, sf::Packet& message)
{
	SceneMessageType t = (SceneMessageType)type;
	switch (t)
	{
	case Scene::MT_CreateObject: {
		int netClass;
		int networkID;
		message >> networkID;
		message >> netClass;
		float3 position, scale;
		DirectX::SimpleMath::Quaternion rotation;
		message >> position;
		message >> rotation;
		message >> scale;
		std::shared_ptr<GameObject> obj = createObjectFromNetworkClass((NetworkObjectIdentifier::NetworkClass)netClass);
		obj->setClient(networkID);
		addGameObject(obj);
		obj->setPosition(position);
		obj->setRotation(rotation);
		obj->setScale(scale);
		//ErrorLogger::log("(Scene::onMessage) Created network object [" + std::to_string(netClass) + "] with NetworkID(" + std::to_string(networkID) + ")"); // useful debug message
		break;
	}
	}
}

bool Scene::removeGameObject(std::shared_ptr<GameObject> obj)
{
	// find
	for (size_t iObj = 0; iObj < m_gameObjects->size(); iObj++)
	{
		if (obj == m_gameObjects->at(iObj))
		{
			removeGameObject(iObj);
			return true;
		}
	}
	return false; // didnt find object
}

std::shared_ptr<GameObject> Scene::createNetworkGameObject(NetworkObjectIdentifier::NetworkClass networkClass, float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale)
{
	std::shared_ptr<GameObject> obj = createObjectFromNetworkClass(networkClass);
	if (obj.get())
	{
		// set network id
		obj->setHost(NetworkObjectIdentifier::CreateNetworkID()); // generate and set network id
		// add to scene
		addGameObject(obj);
		obj->setPosition(position);
		obj->setRotation(rotation);
		obj->setScale(scale);

		// sync to other clients
		sf::Packet message = NetworkObjectIdentifier::createObjectMessage(MT_CreateObject);
		message << obj->getNetworkID();
		int netClass = (int)networkClass;
		message << netClass;
		message << position;
		message << rotation;
		message << scale;
		NetworkObjectIdentifier::broadcastMessage(message);

		//ErrorLogger::log("(Scene::createNetworkGameObject) Created network object [" + std::to_string(networkClass) + "] with NetworkID(" + std::to_string(obj->getNetworkID()) + ")"); // useful debug message
	}
	return obj;
}

std::shared_ptr<GameObject> Scene::getGameObject(InstanceID id)
{
	for (size_t i = 0; i < m_gameObjects->size(); i++)
	{
		if (m_gameObjects->at(i)->getID() == id)
			return m_gameObjects->at(i);
	}
	return std::shared_ptr<GameObject>();
}

const std::vector<std::shared_ptr<GameObject>>* Scene::getGameObjects()
{
	return m_gameObjects.get();
}

const std::vector<std::shared_ptr<GameObject>>* Scene::getGameObjects(Taggable::Tag tag)
{
	return m_gameObjects_tagReference[tag].get();
}

void Scene::reset()
{
}

void Scene::init()
{

}

void Scene::update(double dt)
{
	for (size_t i = 0; i < m_gameObjects->size(); i++)
		m_gameObjects->at(i)->update(dt);
	cleanGameObjectList(); // remove all gameobject marked for deletion
	collectMessages();
	
	m_pathfindingManager.update(dt);
}

void Scene::imgui_properties()
{
	ImGui::Text("GameObjects: %i", m_gameObjects->size());
	if (ImGui::TreeNode("ClassID References"))
	{
		for (size_t i = 0; i < m_gameObjects_classIDReference.size(); i++)
			ImGui::Text("Ref[%i]: %i", i, m_gameObjects_classIDReference[i]->size());
		ImGui::TreePop();
	}
	if (ImGui::TreeNode("Tag References"))
	{
		for (size_t i = 0; i < Taggable::Tag::NrOfTags; i++)
			ImGui::Text("Ref[%i]: %i", i, m_gameObjects_tagReference[i]->size());
		ImGui::TreePop();
	}
}

void Scene::cleanGameObjectList()
{
	for (int iObj = (int)m_gameObjects->size() - 1; iObj >= 0; iObj--)
	{
		if (m_gameObjects->at(iObj)->isMarkedForDeletion())
			removeGameObject(iObj);
	}
}

std::shared_ptr<GameObject> Scene::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	std::shared_ptr<GameObject> obj;

	// terrain
	if (m_mc->raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
		obj = m_mc;

	// bounding box
	const std::vector<std::shared_ptr<ImpenetrableBox>>* boxes = getGameObjects<ImpenetrableBox>();
	for (size_t i = 0; i < boxes->size(); i++)
	{
		if (boxes->at(i)->raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
			obj = boxes->at(i);
	}

	// minerals
	const std::vector<std::shared_ptr<Mineral>>* minerals = getGameObjects<Mineral>();
	for (size_t i = 0; i < minerals->size(); i++)
	{
		if (minerals->at(i)->mineralRaycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
			obj = minerals->at(i);
	}

	return obj;
}

Scene::Scene() : NetworkObjectIdentifier(NetworkObjectIdentifier::ReservedIdentifier::RI_Scene)
{
	m_gameObjects = std::make_shared<std::vector<std::shared_ptr<GameObject>>>();
	for (size_t i = 0; i < Taggable::Tag::NrOfTags; i++)
		m_gameObjects_tagReference[i] = std::make_shared<std::vector<std::shared_ptr<GameObject>>>();

	m_heldDynamite = nullptr;

	Physics* physics = Physics::get();
	m_sceneId = Physics::get()->createScene();
	Physics::get()->setActiveScene(m_sceneId);

	//Load meshes
	preloadMeshes();

	//float oldDensity = 130 / 20;
	float density = 130 / 20;
	float scale = 20.f;

	if (Client::getInstance()->m_networkActive && Client::getInstance()->m_gameState != ClientGameState::offline)
	{
		scale = Client::getInstance()->m_lobbySettings.mapsize;
	}

	int size = (int)density * (int)scale;

	m_mc->link(this);
	m_mc->init(size, size, size, scale);

	m_eam->setScene(this);

	m_player.link(this);
	m_player.initialize();
	m_player.setScale(0.25f);
	m_player.load("sphere.fbx");

	m_pathfindingManager.link(this);

}

Scene::~Scene()
{
	Physics::get()->setActiveScene(m_sceneId);
	Physics::get()->destroyScene(m_sceneId);

	m_pathfindingManager.waitUntilEmpty(); // must wait until all created threads are finished
}
