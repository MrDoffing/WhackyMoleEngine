#pragma once
#include "GameObject.h"
#include "IPlayer.h"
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

class EnemyPlayer : public GameObject, public IPlayer, EventListener
{
private:
	DrawableAnimation m_animated_character;
	float lastY = 0.f;

	//DrawableMesh m_mesh_character;
	ClientID m_serverId = CLIENT_ID_NULL;
	std::string m_name = "NameUndefined"; // Holds enemy player name
	float3 m_dir; //Dont think we need this here
	float3 m_color;
	float m_scale;
	bool m_hit = false;
	float m_timer = 1.f;
	float m_health = 0.f;

	int m_scoreInv = 0;
	MineralDepositEffect m_depositEffect;
	float m_timeSinceDeposit = 99.0f;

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
	Sound m_takeDamageSound;
	Sound m_deathSound;
	Sound m_quickPickDigSound;
	Sound m_quickPickIdleSound;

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
	Sound m_sound_jetpackThruster;
	Sound m_sound_jetpackDash;

	// Drawing
	void _draw(const float4x4& matrix)override;
	void initMineralBagParticleSystem();

	//AnimationMapping 
	std::map<NetShared::AnimationEvent::AnimationType, int> netAnimEnumToId;
	void setUpAnimationIds();

	//Power up timers
	std::bitset<(size_t)PowerupType::LENGTH> m_powerupStates;

	// Event System
	void onEvent(const Event* e);

public:
	EnemyPlayer(ClientID id, std::string name, float3 pos, DirectX::SimpleMath::Quaternion rot, float3 dir, float3 color, float health);
	~EnemyPlayer();

	void onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message);

	void setDig(bool state);
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);
	void setTeammate(bool state);
	bool isTeammate() const;
	void setDepositing(bool state);
	void setDepositTarget(float3 target);
	ClientID getClientID() const;

	void playQuickPickSound(bool digging);
	void pauseQuickPickSound();

	void lerpToPos(float3 pos);
	void setTargetRotation(Quaternion rotation);
	void jumpToPos(float3 pos);

	void setScoreInv(int score);

	void setAnimation(NetShared::AnimationEvent animation);

	void startDigAnimation();

	void takeDamage(float newHealth, float distanceToPlayer);
	void takeDamage(float damage);

	void initialize(Scene* sc);

	void update(double dt) override;
	DirectX::BoundingBox getLocalBoundingBox() const override;
	void setColor(float3 color);
	float3 getColor() const;
	std::string getPlayerName() const;
	ClientID getServerId();
	void setHit(bool hit);

	// Player Interface
	GameObject* getObject() override;
	float getMaxHealth() const override;
	float getHealth() const override;
	int getBagScore() const override;
	int getBankScore() const override;
	bool isAlive() const override;
	void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) override;
};