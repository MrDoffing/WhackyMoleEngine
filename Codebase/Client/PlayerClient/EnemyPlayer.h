#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Client.h"
class EnemyPlayer : public GameObject
{
private:
	std::string m_modelName;
	int m_id;

	float3 m_color;
	physx::PxRigidDynamic* m_actor;

public: 
	EnemyPlayer();
	~EnemyPlayer();

	void setId(int id );
	void setActorName();
	void setData(int id, float3 pos, float3 rot, float3 dir, float3 color);

	void _draw(const float4x4& matrix)override;
	void initActor(physx::PxPhysics* physics, physx::PxScene* scene);

};