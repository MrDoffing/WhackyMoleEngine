#pragma once
#include "GameObject.h"
#include "PlayerObject.h"
#include "GrapplingHook.h"
#include "AudioController.h"
#include "NetworkUtility.h"
#include "Spotlight.h"
#include "ParticleSystem.h"
#include "DrawableMesh.h"
#include "DrawableAnimation.h"
#include "MineralDepositEffect.h"
#include "EventListener.h"
#include "PlayerStateMessages.h"
#include "SoundEntity.h"

class EnemyPlayer : public PlayerObject, EventListener
{
private:
	DrawableAnimation m_animated_character;
	float lastY = 0.f;

	//DrawableMesh m_mesh_character;
	std::wstring m_name = L"NameUndefined"; // Holds enemy player name
	float3 m_dir; //Dont think we need this here
	float3 m_color;
	float m_scale;
	bool m_hit = false;
	float m_timer = 1.f;
	float m_health = 0.f;

	MineralDepositEffect m_depositEffect;

	float3 m_targetPos = float3(0, 0, 0);
	Quaternion m_targetRot;

	//Pickaxe m_pickaxe;
	GrapplingHook m_grapplingHook;

	bool m_digging = false;
	bool m_grappling = false;
	GrappleData m_grapplingData;

	// Teammate params
	bool m_isTeammate; // (Default: false)

	// Sounds
	SoundEntity m_takeDamageSound;
	SoundEntity m_deathSound;

	// MineralBag
	DrawableMesh m_meshMineralBag; // probably replace with animated later
	std::vector<std::string> m_mineralBagMeshNames = { "inventory_bag_0.fbx", "inventory_bag_1.fbx", "inventory_bag_2.fbx" };
	int m_activeMineralBag = -1;
	std::shared_ptr<ParticleSystem> m_mineralBagParticleSystem;

	// Headlamp
	const std::string m_headlampLightCookie = "lightCookie.jpg";
	Spotlight m_headlamp = Spotlight(float3(), 6.f, float3(1.f), float3(1.f), DegreeToRadian(30.f), 2);

	// Jetpack
	ParticleSystem m_system_leftThruster;
	ParticleSystem m_system_rightThruster;
	ParticleSystem m_system_leftThrusterDash;
	ParticleSystem m_system_rightThrusterDash;
	SoundEntity m_sound_jetpackThruster;
	SoundEntity m_sound_jetpackDash;

private:
	void _draw(const float4x4& matrix)override;
	void _update(double dt) override;

	void initMineralBagParticleSystem();

	//AnimationMapping 
	std::map<NetShared::AnimationEvent::AnimationType, int> netAnimEnumToId;
	void setUpAnimationIds();

	//Power up timers
	std::bitset<(size_t)PowerupType::LENGTH> m_powerupStates;

	// Event System
	void onEvent(const Event* e);

public:
	EnemyPlayer(I_Player* playerInterface, std::wstring name, float3 pos, DirectX::SimpleMath::Quaternion rot, float3 dir, float3 color, float health, bool isTeammate);
	~EnemyPlayer();
	
	void onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message) override;

	void setDig(bool state);
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);
	void setTeammate(bool state);
	bool isTeammate() const;
	void setDepositing(bool state);
	void setDepositTarget(float3 target);

	void lerpToPos(float3 pos);
	void setTargetRotation(Quaternion rotation);
	void jumpToPos(float3 pos);

	void setAnimation(NetShared::AnimationEvent animation);

	void startDigAnimation();

	void takeDamage(float newHealth, float distanceToPlayer);
	void takeDamage(float damage);

	void initialize(Scene* sc);

	DirectX::BoundingBox getLocalBoundingBox() const override;
	void setColor(float3 color);
	float3 getColor() const;
	std::wstring getPlayerName() const;

	/* I_PlayerEvents Interface */
	void onHealthChanged(float previousHealth) override;
	void onBagChanged(int previousBag)  override {}
	void onBankChanged(int previousBank) override {}
	void onDeath() override {}
	void onRespawn() override {}
	void onRegenerate(bool isStarting) override {}
};