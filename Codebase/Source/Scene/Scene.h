#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCubeHandler.h"
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Dynamite.h"
#include "PointLight.h"
#include "PlayerClient.h"
#include "DepositStation.h"
#include "Physics.h"
#include "GrapplingRope.h"
#include "EnemyPlayer.h"
#include "BotPlayer.h"
#include "Network.h"
#include "Mineral.h"
#include "MineralShard.h"
#include "MineralDrop.h"
#include "EnvironmentalAudioManager.h"
#include "PathfindingManager.h"
#include "MatchMusicManager.h"
#include "CullingTrees.h"
#include "ECS_Entity.h"
#include "PowerupDebugger.h"

class Scene : private NetworkObjectIdentifier
{
public:
	enum NetworkClass : uint8_t {
		NOT_PlayerState,
		NOT_MatchState,
		NOT_Worm,
		NOT_Hotspot,
		NOT_Mineral,
		NOT_Decoration,
		NOT_BagDrop,
		NOT_Shard,
		NOT_PowerupBox,
		NOT_Powerup,
		NOT_DepositStation,
		NOT_Bomb,
		NOT_ClusterBomb,
		NOT_DetonableSticky,
		NOT_Rocket,
		NOT_BoomerangPickaxe,
		NOT_MagneticBomb,
		NOT_Nuke,
		NOT_Laser,
		NOT_drillRocket,
		NOT_MineralMagnet
	};
	struct NetworkObjectData {
		ClientID clientId_owner = CLIENT_ID_NULL;
		NetworkID networkId = NETWORK_ID_NULL;
		NetworkClass networkClass = (NetworkClass)-1;
		float3 position;
		DirectX::SimpleMath::Quaternion rotation;
		float3 scale;
	};
private:

	/* Removes gameobject at the specified index. Also removes all references. */
	void removeGameObject(size_t idx);
	void resizeClassIDList(size_t size);
	void resizeECSList(size_t size);

	static std::shared_ptr<GameObject> createObjectFromNetworkClass(NetworkClass networkClass);

	enum SceneMessageType : INT32 {
		MT_CreateObject,
		MT_DeleteObject
	};
	void onInternalMessage(int type, DataStream& message) override;

public:
	// GameObjects
	std::shared_ptr<std::vector<std::shared_ptr<GameObject>>> m_gameObjects;
	std::vector<std::shared_ptr<std::vector<std::shared_ptr<GameObject>>>> m_gameObjects_classIDReference;
	std::shared_ptr<std::vector<std::shared_ptr<GameObject>>> m_gameObjects_tagReference[Taggable::Tag::NrOfTags];
	std::vector<std::shared_ptr<std::vector<ECS_Entity*>>> m_gameObjects_ECSComponents;

	// MarchingCube
	std::shared_ptr<MarchingCubeHandler> m_mc;

	// EnvironmentalAudioManager
	std::shared_ptr<EnvironmentalAudioManager> m_eam;

	// Match Music Manager
	MatchMusicManager m_musicManager;

	// Powerup Debugger
	PowerupDebugger m_powerupDebugger;

	// Player
	std::shared_ptr<PlayerClient> m_player;
	std::shared_ptr<SceneID> m_sceneId;

	// Octree
	Octree<std::shared_ptr<GameObject>> m_octree;
	std::vector<std::shared_ptr<GameObject>> m_nonCulledObjects; // objects not placed in octree and are not culled against camera frustum.
	bool m_showOctree = false;

	PathfindingManager m_pathfindingManager;

	bool m_EnableTerrainCollision = true;

public:

	/* Add gameobject to scene list. Links gameobject to scene. */
	void addGameObject(std::shared_ptr<GameObject> obj);
	/* Creates gameobject and adds it to scene list and links object to scene. Returns gameobject reference. */
	template<typename TYPE>
	std::shared_ptr<TYPE> createGameObject();
	std::shared_ptr<GameObject> createNetworkGameObject(NetworkClass networkClass, float3 position = float3(), Quaternion rotation = Quaternion(), float3 scale = float3(1.f));

	/* Find (linear search) and return gameobject with specified instance id */
	std::shared_ptr<GameObject> getGameObject(InstanceID id);
	/* Find (linear search) and return gameobject with specified network id */
	std::shared_ptr<GameObject> getGameObject(NetworkID id);
	/* Fetch all gameobjects in the scene */
	const std::vector<std::shared_ptr<GameObject>>* getGameObjects();
	/* Fetch gameobjects with a specific tag in the scene */
	const std::vector<std::shared_ptr<GameObject>>* getGameObjects(Taggable::Tag tag);
	/* Fetch gameobjects with a specific class in the scene */
	template<typename TYPE>
	const std::vector<std::shared_ptr<TYPE>>* getGameObjects();
	/* Fetch gameobjects with a specific class in the scene */
	template<typename COMPONENT>
	const std::vector<ECS_Entity*>& getECSEntitiesWithComponent();

	/* Removes gameobject from scene. Important to call method as it deletes references as well. */
	bool removeGameObject(std::shared_ptr<GameObject> obj);

	/* Removes gameobjects marked for deletion */
	void cleanGameObjectList();

	std::shared_ptr<GameObject> raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal);

	/* Restarts game scene back to original state */
	void reset();

	void init(DirectX::BoundingBox sceneArea);

	void update(double dt);

	void draw();

	void imgui_properties();
	void imgui_cheatSheet();

	PlayerClient& getPlayer() const;

	Scene();
	~Scene();
};

template<typename TYPE>
inline std::shared_ptr<TYPE> Scene::createGameObject()
{
	std::shared_ptr<TYPE> gobj = std::make_shared<TYPE>();
	addGameObject(gobj);
	return gobj;
}

template<typename TYPE>
inline const std::vector<std::shared_ptr<TYPE>>* Scene::getGameObjects()
{
	int cid = Identifier::GetClassID<TYPE>();
	if (cid == CLASS_ID_NULL)
	{
		ErrorLogger::logWarning("(Scene::getGameObjects) Failed fetching gameobject list of specific type! Has Invalid ClassID!");
		return nullptr;
	}
	// resize if to small
	if (cid >= m_gameObjects_classIDReference.size())
		resizeClassIDList((size_t)cid + 1);

	return (const std::vector<std::shared_ptr<TYPE>>*)m_gameObjects_classIDReference[cid].get(); // successful fetch
}

template<typename COMPONENT>
inline const std::vector<ECS_Entity*>& Scene::getECSEntitiesWithComponent()
{
	ECS_ID id = ECS_Entity::GetID<COMPONENT>();
	// resize if to small
	if (id >= m_gameObjects_ECSComponents.size())
		resizeECSList(id + 1);

	return *(const std::vector<ECS_Entity*>*)m_gameObjects_ECSComponents[id].get(); // successful fetch
}

inline DataStream& operator << (DataStream& packet, const Scene::NetworkObjectData& data)
{
	packet << data.clientId_owner;
	packet << data.networkId;
	packet << data.networkClass;
	packet << data.position;
	packet << data.rotation;
	packet << data.scale;
	return packet;
}
inline DataStream& operator >>(DataStream& packet, Scene::NetworkObjectData& data)
{
	packet >> data.clientId_owner;
	packet >> data.networkId;
	packet.extract((void*)&data.networkClass, sizeof(uint8_t));
	packet >> data.position;
	packet >> data.rotation;
	packet >> data.scale;
	return packet;
}