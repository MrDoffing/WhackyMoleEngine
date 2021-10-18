#pragma once
#include "GameObject.h"

class EnemyPlayer : public GameObject
{
private:
	std::string m_modelName;
	int m_id;
	float3 m_dir; //Dont think we need this here
	float3 m_color;
	float m_scale;
	physx::PxRigidDynamic* m_actor;
	bool m_hit = false;
	void _draw(const float4x4& matrix)override;
	float m_timer = 1.f;


public: 
	EnemyPlayer(int id, float3 pos, float3 rot, float3 dir, float3 color);
	EnemyPlayer();
	~EnemyPlayer();

	void setId(int id );
	void setActorName();
	void setData(int id, float3 pos, float3 rot, float3 dir, float3 color);

	
	void initActor(physx::PxPhysics* physics, physx::PxScene* scene);

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void setColor(float3 color);
	int getId();
	void setHit(bool hit);
};