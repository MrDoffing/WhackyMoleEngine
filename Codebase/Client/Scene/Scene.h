#pragma once
#include "SimpleDirectX.h"
#include "PipelineState.h"
#include "MarchingCubeHandler.h"
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Dynamite.h"
#include "Light.h"
#include "PlayerClient.h"
#include "Physics.h"

class Scene
{
private:
	/*  */
	void removeGameObject(size_t idx);
	bool removeGameObject(std::shared_ptr<GameObject> obj);

public:
	std::vector<std::shared_ptr<GameObject>> m_gameObjects;
	std::vector<std::vector<std::shared_ptr<GameObject>>> m_gameObjects_classIDReference;
	std::vector<std::shared_ptr<GameObject>> m_gameObjects_tagReference[Taggable::Tag::NrOfTags];


	MarchingCubeHandler m_mc;
	std::vector<Light> m_lights;
	DrawableMesh m_obj;

	Physics m_physics;
	bool m_EnableTerrainCollision = true;

	std::shared_ptr<Dynamite> m_heldDynamite;


	PlayerClient m_player;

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

	void addGameObject(std::shared_ptr<GameObject> obj);
	template<typename TYPE>
	std::shared_ptr<TYPE> createGameObject();

	const std::vector<std::shared_ptr<GameObject>>& getGameObjects();
	const std::vector<std::shared_ptr<GameObject>>& getGameObjects(Taggable::Tag tag);
	template<typename TYPE>
	const std::vector<std::shared_ptr<GameObject>>* getGameObjects();

	/* Restarts game scene back to original state */
	void reset();

	void init();

	void cleanGameObjectList();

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
inline const std::vector<std::shared_ptr<GameObject>>* Scene::getGameObjects()
{
	int cid = Identifier::checkClassID<TYPE>();
	if (cid == -1) {
		ErrorLogger::logWarning("(Scene::getGameObjects) Failed fetching gameobject list of specific type! Has Invalid ClassID!");
		return nullptr;
	}
	if (cid >= m_gameObjects_classIDReference.size()) {
		return nullptr;
	}

	return &m_gameObjects_classIDReference[cid]; // succesful fetch
}
