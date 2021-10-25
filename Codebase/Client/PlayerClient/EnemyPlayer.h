#pragma once
#include "GameObject.h"
#include "Pickaxe.h"
#include "GrapplingHook.h"
#include "AudioController.h"
#include "NetworkUtility.h"

class EnemyPlayer : public GameObject
{
private:
	std::string m_modelName;
	int m_serverId;
	float3 m_dir; //Dont think we need this here
	float3 m_color;
	float m_scale;
	bool m_hit = false;
	void _draw(const float4x4& matrix)override;
	float m_timer = 1.f;
	float m_health = 0.f;
	
	Pickaxe m_pickaxe;
	GrapplingHook m_grapplingHook;

	bool m_digging = false;
	bool m_grappling = false;
	GrappleData m_grapplingData;

	//Sound stuff
	SoundID m_takeDamageSound;

public: 
	EnemyPlayer(int id, float3 pos, float3 rot, float3 dir, float3 color, float health);
	EnemyPlayer();
	~EnemyPlayer();

	void setServerId(int id );
	void setData(int id, float3 pos, float3 rot, float3 dir, float3 color);

	void setDig(bool state);
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);

	void printActerPos();
	void takeDamage(float newHealth, float distanceToPlayer);

	void initActor(); //Is this supposed to be removed?
	void initialize(Scene* sc);

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void setColor(float3 color);
	int getServerId();
	void setHit(bool hit);
};