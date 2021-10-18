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

	bool m_EnableTerrainCollision = true;

	std::shared_ptr<Dynamite> m_heldDynamite;

	std::vector<Bank> m_banks;
	std::vector<EnemyPlayer> m_enemyDummies;

	struct ExplodingLight
	{
		Light m_expLight;
		double m_expTimer = 0.1;
	};
	std::vector<ExplodingLight> m_explodingLights;

	// super important
	struct Slicer
	{
		DrawableMesh m_object;

		float3 m_pos;
		float3 m_side = float3(1, 0, -1);
		float m_incLength = 0.02f;
		int m_nrDestoyBalls = 10;
		float m_destroyRadius = 0.5f;

		// animation
		float3 m_pointA;
		float3 m_pointB;
		float m_interValue = -1.f;
		float m_height = 0.7f;
		float m_aSpeed = 0.4f;

		void slice(MarchingCubeHandler& mc)
		{
			for (float i = 0; i < m_nrDestoyBalls; i++)
			{
				float3 offset = m_side * (i - m_nrDestoyBalls / 2) * m_incLength;
				float3 pos = m_pos + offset;
				mc.destroySphere(pos, m_destroyRadius);
			}
		}

		void update(double dt)
		{
			if (m_interValue >= 0)
			{
				m_interValue += (float)dt * m_aSpeed;
				m_pos = float3::Lerp(m_pointA, m_pointB, m_interValue);
				m_pos.y += m_height;
				m_object.setPosition(m_pos);
				// finished slice
				if (m_interValue > 1.f)
				{
					m_interValue = -1.f;
					m_height -= 0.08f;
				}
			}
		}

		void setAnimationPoints(float3 a, float3 b, float height)
		{
			m_pointA = a;
			m_pointB = b;
			m_height = height;
		}
	};
	Slicer m_slicer;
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
