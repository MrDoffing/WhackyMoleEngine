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
#include "GrapplingRope.h"

class Scene
{
public:
	MarchingCubeHandler m_mc;
	std::vector<Light> m_lights;
	DrawableMesh m_obj;

	Physics m_physics;
	bool m_EnableTerrainCollision = true;

	std::shared_ptr<Dynamite> m_heldDynamite;
	std::vector<std::shared_ptr<Dynamite>> m_dynamites;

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
	/* Restarts game scene back to original state */
	void reset();

	void init();

	Scene();
	~Scene();

	
};

