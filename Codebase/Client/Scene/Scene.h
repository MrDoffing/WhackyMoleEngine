#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCubeHandler.h"
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Dynamite.h"
#include "Light.h"
#include "PlayerClient.h"
#include "Bank.h"
#include "Physics.h"
#include "GrapplingRope.h"
#include "EnemyPlayer.h"
#include "Client.h"

class Scene
{
private:
	std::vector<std::shared_ptr<GameObject>> m_tempList; // data not used for anything. This variable is returned when calling getGameObjects() and not finding anything.
private:
	/* Removes gameobject at the specified index. Also removes all references. */
	void removeGameObject(size_t idx);

public:
	// GameObjects
	std::vector<std::shared_ptr<GameObject>> m_gameObjects;
	std::vector<std::vector<std::shared_ptr<GameObject>>> m_gameObjects_classIDReference;
	std::vector<std::shared_ptr<GameObject>> m_gameObjects_tagReference[Taggable::Tag::NrOfTags];
	// MarchingCube
	MarchingCubeHandler m_mc;
	// Player
	PlayerClient m_player;


	std::vector<Light> m_lights;
	DrawableMesh m_obj;

	physx::PxRigidActor* m_ground;
	std::shared_ptr<SceneID> m_sceneId;

	std::vector<DrawableMesh> m_minerals;
	bool m_EnableTerrainCollision = true;

	std::shared_ptr<Dynamite> m_heldDynamite;

	GrapplingRope m_rope;
	DrawableMesh m_hook;
	float m_hookFactor = 0;
	float m_hookMaxDistance = 5;
	float m_hookMaxVelocity = 7;
	float m_hookRopeMinLength = 0.5f;
	bool m_hookGrab = false;
	enum HookState {
		Hook_Inactive = 0,
		Hook_Throw = 1,
		Hook_Grabbed = 2,
		Hook_Retract = 3
	} m_hookState = Hook_Inactive;
	float3 m_hookStart, m_hookForward;
	float3 m_hookDest;

	std::vector<Bank> m_banks;
	std::vector<EnemyPlayer> m_enemyDummies;

	struct ExplodingLight
	{
		Light m_expLight;
		double m_expTimer = 0.1;
	};
	std::vector<ExplodingLight> m_explodingLights;

public:

	/* Add gameobject to scene list. Links gameobject to scene. */
	void addGameObject(std::shared_ptr<GameObject> obj);
	template<typename TYPE>
	/* Creates gameobject and adds it to scene list and links object to scene. Returns gameobject reference. */
	std::shared_ptr<TYPE> createGameObject();

	/* Find (linear search) and return gameobject with specified instance id */
	std::shared_ptr<GameObject> getGameObject(InstanceID id);
	/* Fetch all gameobjects in the scene */
	const std::vector<std::shared_ptr<GameObject>>* getGameObjects();
	/* Fetch gameobjects with a specific tag in the scene */
	const std::vector<std::shared_ptr<GameObject>>* getGameObjects(Taggable::Tag tag);
	/* Fetch gameobjects with a specific class in the scene */
	template<typename TYPE>
	const std::vector<std::shared_ptr<TYPE>>* getGameObjects();

	/* Removes gameobject from scene. Important to call method as it deletes references as well. */
	bool removeGameObject(std::shared_ptr<GameObject> obj);

	/* Removes gameobjects marked for deletion */
	void cleanGameObjectList();

	/* Restarts game scene back to original state */
	void reset();

	void init();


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
	if (cid == -1) {
		ErrorLogger::logWarning("(Scene::getGameObjects) Failed fetching gameobject list of specific type! Has Invalid ClassID!");
		return (std::vector<std::shared_ptr<TYPE>>*)&m_tempList;
	}
	if (cid >= m_gameObjects_classIDReference.size()) {
		return (std::vector<std::shared_ptr<TYPE>>*)&m_tempList;
	}

	return (std::vector<std::shared_ptr<TYPE>>*)&m_gameObjects_classIDReference[cid]; // succesful fetch
}
