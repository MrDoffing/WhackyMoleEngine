#pragma once
#include "GameObject.h"
#include "Pickaxe.h"
#include "GrapplingHook.h"

class EnemyPlayer : public GameObject
{
private:
	std::string m_modelName;
	int m_serverId;
	float3 m_dir; //Dont think we need this here
	float3 m_color;
	float m_scale;
	physx::PxRigidDynamic* m_actor = nullptr;
	bool m_hit = false;
	void _draw(const float4x4& matrix)override;
	float m_timer = 1.f;
	
	Pickaxe m_pickaxe;
	GrapplingHook m_grapplingHook;

	bool m_digging = false;
	bool m_grappling = false;

public: 
	EnemyPlayer(int id, float3 pos, float3 rot, float3 dir, float3 color);
	EnemyPlayer();
	~EnemyPlayer();

	void setServerId(int id );
	void setActorName();
	void setData(int id, float3 pos, float3 rot, float3 dir, float3 color);

	void setDig(bool state);
	void setGrapple(bool state);

	void initActor();
	void initialize(Scene* sc);

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void setColor(float3 color);
	int getServerId();
	void setHit(bool hit);
};