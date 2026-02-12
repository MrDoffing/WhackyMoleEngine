#include "pch.h"
#include "Scene.h"
#include "MineralPlacer.h"
#include "TextureRepository.h"
#include "AnimationRepository.h"
#include "ImpenetrableBox.h"
#include "Mineral.h"
#include "DecorationObject.h"
#include "MineralDrop.h"
#include "Powerup.h"
#include "Worm.h"
#include "DepositStation.h"
#include "MineralHotspot.h"
#include "ClusterBomb.h"
#include "DetonableSticky.h"
#include "Rocket.h"
#include "MagneticBomb.h"
#include "BoomerangPickaxe.h"
#include "ShovelHook.h"
#include "PlayerState.h"
#include "MatchState.h"
#include "Profiler.h"
#include "NuclearBomb.h"
#include "DrillRocket.h"
#include "MineralMagnet.h"
#include "SpringGlove.h"

void Scene::addGameObject(std::shared_ptr<GameObject> obj)
{
	if (!obj.get())
		return;

	obj->link(this);
	// add to list
	m_gameObjects->push_back(obj);
	// add to class id list
	int cid = (int)obj->getClassID();
	if (cid != CLASS_ID_NULL)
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
	// add to ECS list
	ECS_Entity* ECSEntity = obj.get();
	for (size_t i = 0; i < ECSEntity->m_components.size(); i++)
	{
		ECS_ID ecs_id = ECSEntity->m_components[i].id;
		if (m_gameObjects_ECSComponents.size() <= ecs_id)
			resizeECSList(ecs_id + 1);
		m_gameObjects_ECSComponents[ecs_id]->push_back(ECSEntity);
	}

	// add to octree
	if (obj->m_useOctree)
		m_octree.add(obj->getBoundingBox(), obj, false);
	else
		m_nonCulledObjects.push_back(obj);

	obj->onInitilization();
}

void Scene::removeGameObject(size_t idx)
{
	std::shared_ptr<GameObject> obj = m_gameObjects->at(idx);

	// sync to other clients if destroyed a networked connected host object 
	if (obj->getNetworkID() != NETWORK_ID_NULL && obj->isHost())
	{
		NetworkMessageDestination destination = NetworkMessageDestination::Others;
		ObjectMessage message = NetworkObjectIdentifier::createInternalMessage(Scene::SceneMessageType::MT_DeleteObject, destination);
		message << obj->getNetworkID();
		message.send();
	}

	// unlink from scene
	obj->onDestruction();
	obj->unlink();
	// remove from class reference list
	int cid = (int)obj->getClassID();
	if (cid != CLASS_ID_NULL)
	{
		if (m_gameObjects_classIDReference.size() > cid)
		{
			std::erase(*m_gameObjects_classIDReference[cid], obj);
		}
	}
	else
		ErrorLogger::logWarning("(Scene::removeGameObject) Failed removing object from class reference list! Has invalid ClassID!");
	// remove from reference lists
	for (size_t iTag = 0; iTag < Taggable::Tag::NrOfTags; iTag++)
	{
		if (obj->hasTag((Taggable::Tag)iTag))
		{
			std::erase(*m_gameObjects_tagReference[iTag], obj);
		}
	}
	// remove from ECS list
	ECS_Entity* ECSEntity = obj.get();
	for (size_t iComponent = 0; iComponent < ECSEntity->m_components.size(); iComponent++)
	{
		ECS_ID ecs_id = ECSEntity->m_components[iComponent].id;
		if (m_gameObjects_ECSComponents.size() > ecs_id)
		{
			std::erase(*m_gameObjects_ECSComponents[ecs_id], ECSEntity);
		}
	}
	// remove from list
	m_gameObjects->erase(m_gameObjects->begin() + idx);
	// remove from octree
	if (obj->m_useOctree)
		m_octree.remove(obj);
	else
	{
		std::erase(m_nonCulledObjects, obj);
	}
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

void Scene::resizeECSList(size_t size)
{
	m_gameObjects_ECSComponents.resize(size);
	for (size_t i = 0; i < m_gameObjects_ECSComponents.size(); i++)
	{
		if (m_gameObjects_ECSComponents[i].get() == nullptr)
			m_gameObjects_ECSComponents[i] = std::make_shared<std::vector<ECS_Entity*>>();
	}
}

std::shared_ptr<GameObject> Scene::createObjectFromNetworkClass(NetworkClass networkClass)
{
	std::shared_ptr<GameObject> obj;
	switch (networkClass)
	{
	case NetworkClass::NOT_PlayerState:
		obj = std::make_shared<PlayerState>();
		break;
	case NetworkClass::NOT_MatchState:
		obj = std::make_shared<MatchState>();
		break;
	case NetworkClass::NOT_Worm:
		obj = std::make_shared<Worm>();
		break;
	case NetworkClass::NOT_Hotspot:
		obj = std::make_shared<MineralHotspot>();
		break;
	case NetworkClass::NOT_Mineral:
		obj = std::make_shared<Mineral>();
		break;
	case NetworkClass::NOT_Decoration:
		obj = std::make_shared<DecorationObject>();
		break;
	case NetworkClass::NOT_BagDrop:
		obj = std::make_shared<MineralDrop>();
		break;
	case NetworkClass::NOT_Shard:
		obj = std::make_shared<MineralShard>();
		break;
	case NetworkClass::NOT_PowerupBox:
		obj = std::make_shared<PowerupBox>();
		break;
	case NetworkClass::NOT_Powerup:
		obj = std::make_shared<Powerup>();
		break;
	case NetworkClass::NOT_DepositStation:
		obj = std::make_shared<DepositStation>();
		break;
	case NetworkClass::NOT_Bomb:
		obj = std::make_shared<Dynamite>();
		break;
	case NetworkClass::NOT_ClusterBomb:
		obj = std::make_shared<ClusterBomb>();
		break;
	case NetworkClass::NOT_DetonableSticky:
		obj = std::make_shared<DetonableSticky>();
		break;
	case NetworkClass::NOT_Rocket:
		obj = std::make_shared<Rocket>();
		break;
	case NetworkClass::NOT_MagneticBomb:
		obj = std::make_shared<MagneticBomb>();
		break;
	case NetworkClass::NOT_BoomerangPickaxe:
		obj = std::make_shared<BoomerangPickaxe>();
		break;
	case NetworkClass::NOT_ShovelHook:
		obj = std::make_shared<ShovelHook>();
		break;
	case NetworkClass::NOT_Nuke:
		obj = std::make_shared<NuclearBomb>();
		break;
	case NetworkClass::NOT_drillRocket:
		obj = std::make_shared<DrillRocket>();
		break;
	case NetworkClass::NOT_MineralMagnet:
		obj = std::make_shared<MineralMagnet>();
		break;
	case NetworkClass::NOT_SpringGlove:
		obj = std::make_shared<SpringGlove>();
		break;
	}
	return obj;
}

void Scene::onInternalMessage(int type, DataStream& message)
{
	SceneMessageType t = (SceneMessageType)type;
	switch (t)
	{
	case Scene::MT_CreateObject: {
		NetworkObjectData objectData;
		message >> objectData;
		std::shared_ptr<GameObject> obj = createObjectFromNetworkClass(objectData.networkClass);
		obj->setClient(objectData.networkId, objectData.clientId_owner);
		addGameObject(obj);
		obj->setPosition(objectData.position);
		obj->setRotation(objectData.rotation);
		obj->setScale(objectData.scale);
		//ErrorLogger::log("(Scene::onMessage) Created network object [" + std::to_string(objectData.networkClass) + "] with NetworkID(" + std::to_string(objectData.networkId) + ")"); // useful debug message
		break;
	}
	case Scene::MT_DeleteObject: {
		NetworkID networkId;
		message >> networkId;
		if (networkId != NETWORK_ID_NULL) {
			std::shared_ptr<GameObject> object = getGameObject(networkId);
			if (object.get()) {
				object->markForDeletion();
			}
		}
		//ErrorLogger::log("(Scene::onMessage) Deleted network object with NetworkID(" + std::to_string(networkId) + ")"); // useful debug message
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

std::shared_ptr<GameObject> Scene::createNetworkGameObject(NetworkClass networkClass, float3 position, DirectX::SimpleMath::Quaternion rotation, float3 scale)
{
	std::shared_ptr<GameObject> obj = createObjectFromNetworkClass(networkClass);
	if (obj.get())
	{
		ClientID clientId_owner = Network::getInstance()->getClientId();
		// set network id
		obj->setHost(NetworkObjectIdentifier::CreateNetworkID(), clientId_owner); // generate and set network id
		// add to scene
		addGameObject(obj);
		obj->setPosition(position);
		obj->setRotation(rotation);
		obj->setScale(scale);

		// sync to other clients
		NetworkObjectData messageData;
		messageData.clientId_owner = clientId_owner;
		messageData.networkId = obj->getNetworkID();
		messageData.networkClass = networkClass;
		messageData.position = position;
		messageData.rotation = rotation;
		messageData.scale = scale;
		NetworkMessageDestination destination = (NetworkMessageDestination::Others);
		ObjectMessage message = NetworkObjectIdentifier::createInternalMessage(Scene::SceneMessageType::MT_CreateObject, destination);
		message << messageData;
		message.send();

		//ErrorLogger::log("(Scene::createNetworkGameObject) Created network object [" + std::to_string(networkClass) + "] with NetworkID(" + std::to_string(obj->getNetworkID()) + ")"); // useful debug message
	}
	return obj;
}

std::shared_ptr<GameObject> Scene::getGameObject(InstanceID id)
{
	auto found = std::ranges::find(*m_gameObjects, id, [](const std::shared_ptr<GameObject>& obj) {return obj->getID(); });
	if (found != m_gameObjects->end())
		return *found;

	return std::shared_ptr<GameObject>();
}

std::shared_ptr<GameObject> Scene::getGameObject(NetworkID id)
{
	auto found = std::ranges::find(*m_gameObjects, id, [](const std::shared_ptr<GameObject>& obj) {return obj->getNetworkID(); });
	if (found != m_gameObjects->end())
		return *found;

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

void Scene::init(DirectX::BoundingBox sceneArea)
{
	m_octree.changeBoundingBox(sceneArea);
}

void Scene::update(float dt)
{
	NetworkObjectIdentifier::collectMessages();
	Profiler::start("Update Scene");
	// update game objects
	Profiler::start("Update GameObjects");
	for (size_t i = 0; i < m_gameObjects->size(); i++)
		m_gameObjects->at(i)->update(dt);
	Profiler::stop();
	cleanGameObjectList(); // remove all gameobject marked for deletion
	collectMessages();
	// update octree
	Profiler::start("Update Octree");
	for (size_t i = 0; i < m_octree.size(); i++) {
		// Note: Will only update octree if bounding box has changed!
		m_octree.updateElement(i, m_octree[i]->getBoundingBox(), false);
	}
	Profiler::stop();

	m_pathfindingManager.update(dt);

	m_musicManager.update(dt);

	Profiler::stop(); // update scene
}

void Scene::draw()
{
	Profiler::start("Scene Draw");
	Profiler::start("MarchingCube");
	m_mc->draw();
	Profiler::stop(); // MarchingCube

	{ // Draw gameobjects in scene
		// get camera
		Camera& camera = Graphics::getInstance()->getActiveCamera();
		// cull octree
		std::vector<std::shared_ptr<GameObject>*> objects;
		Profiler::start("Octree Culling");
		m_octree.cullElements(camera.getBoundingFrustum(), objects);
		Profiler::stop();
		// draw game objects
		Profiler::start("Draw Calls");
		for (size_t i = 0; i < objects.size(); i++)
			objects[i]->get()->draw();
		Profiler::stop();
		if (m_showOctree)
			Graphics::getInstance()->debugDraw_cullingTree(&m_octree.getBaseNode(), camera.getBoundingFrustum());
		// Draw non culled game objects
		for (size_t i = 0; i < m_nonCulledObjects.size(); i++)
			m_nonCulledObjects[i]->draw();

	}
	Profiler::stop(); // Scene Draw
}

void Scene::imgui_properties()
{
	ImGui::Text("GameObjects: %i", m_gameObjects->size());
	ImGui::Text("Culled/Unculled Object Count: %i / %i", m_gameObjects->size() - m_nonCulledObjects.size(), m_nonCulledObjects.size());
	ImGui::Checkbox("Show Octree", &m_showOctree);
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

void Scene::imgui_cheatSheet()
{
	const std::vector<std::shared_ptr<PlayerState>>& playerStates = *this->getGameObjects<PlayerState>();
	for (std::shared_ptr<PlayerState> state : playerStates) {
		const ImVec4 imColor = ImVec4(state->getData().teamColor.x, state->getData().teamColor.y, state->getData().teamColor.z, 1.f);
		ImGui::PushStyleColor(ImGuiCol_Text, imColor);
		const bool treeOpen = ImGui::TreeNode(static_cast<const void*>(state.get()), wstr2str(state->getData().name).c_str());
		ImGui::PopStyleColor();
		if (treeOpen) {
			state->imgui_cheatSheet();
			ImGui::TreePop();
		}
	}
}

PlayerClient& Scene::getPlayer() const
{
	return *m_player;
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
	const std::vector<std::shared_ptr<ImpenetrableBox>>& boxes = *getGameObjects<ImpenetrableBox>();
	for (auto box : boxes)
	{
		if (box->raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
			obj = box;
	}

	// minerals
	const std::vector<std::shared_ptr<Mineral>>& minerals = *getGameObjects<Mineral>();
	for (auto mineral : minerals)
	{
		if (mineral->mineralRaycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
			obj = mineral;
	}

	// worms
	const std::vector<std::shared_ptr<Worm>>& worms = *getGameObjects<Worm>();
	for (auto worm : worms)
	{
		if (worm->raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
			obj = worm;
	}

	return obj;
}

Scene::Scene()
{
	// Setup static network object
	if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host)
		NetworkObjectIdentifier::setHost(NetworkObjectStaticId::Scene);
	else
		NetworkObjectIdentifier::setClient(NetworkObjectStaticId::Scene);

	m_octree.initialize(DirectX::BoundingBox(float3(0, 0, 0), float3(0, 0, 0)), 4, 5, 0);

	m_gameObjects = std::make_shared<std::vector<std::shared_ptr<GameObject>>>();
	for (size_t i = 0; i < Taggable::Tag::NrOfTags; i++)
		m_gameObjects_tagReference[i] = std::make_shared<std::vector<std::shared_ptr<GameObject>>>();

	Physics* physics = Physics::get();
	m_sceneId = Physics::get()->createScene();
	Physics::get()->setActiveScene(m_sceneId);

	m_mc = std::make_shared<MarchingCubeHandler>();
	m_mc->link(this);

	m_eam = std::make_shared<EnvironmentalAudioManager>();
	m_eam->setScene(this);

	m_powerupDebugger.link(this);

	m_player = std::make_shared<PlayerClient>();
	addGameObject(m_player);
	m_player->setScale(float3::One * 0.25f);

	m_pathfindingManager.link(this);

	m_musicManager.link(this);
	m_musicManager.init();

}

Scene::~Scene()
{
	Physics::get()->setActiveScene(m_sceneId);
	Physics::get()->destroyScene(m_sceneId);

	m_pathfindingManager.waitUntilEmpty(); // must wait until all created threads are finished
}
