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
#include "Toolvisual.h"
#include "PlayerAnimationStateMachine.h"
#include "Palette.h"

class EnemyPlayer : public PlayerObject, PlayerStateMachine::AnimationStateMachine, EventListener
{
	using ActiveWeaponTool = NetShared::ActiveWeaponTool;
private:
	const int m_playerHeadBone = 10; // bone index for head rotation
	DrawableAnimation m_animated_character;
	DrawableMesh m_eyeR;
	DrawableMesh m_eyeL;
	//Mole cosmetics - TODO: system to decide which cosmetic to use (hat, backpack, etc)
	DrawableMesh m_hat;

	ActiveWeaponTool m_activeTool;
	//DrawableMesh m_mesh_character;
	float3 m_dir; //Dont think we need this here
	float3 m_color;
	float m_scale;

	MineralDepositEffect m_depositEffect;

	float3 m_targetPos = float3(0, 0, 0);
	Quaternion m_targetRot;

	//Pickaxe m_pickaxe;
	GrapplingHook m_grapplingHook;
	bool m_isGrappling = false;

	// Teammate params
	bool m_isTeammate; // (Default: false)

	// Sounds
	SoundEntity m_takeDamageSound;
	SoundEntity m_hitSound;
	SoundEntity m_deathSound;

	// MineralBag
	DrawableMesh m_meshMineralBag; // probably replace with animated later
	std::vector<std::string> m_mineralBagMeshNames = { "inventory_bag_0.fbx", "inventory_bag_1.fbx", "inventory_bag_2.fbx" };
	int m_activeMineralBag = -1;
	std::shared_ptr<ParticleSystem> m_mineralBagParticleSystem;

	// Headlamp
	const std::string m_headlampLightCookie = "lightCookie.jpg";
	Spotlight m_headlamp = Spotlight(float3(), 6.f, GamePalette::Headlamp.getRGB(), float3(1.f), DegreeToRadian(30.f), 2);

	// Jetpack
	ParticleSystem m_system_leftThruster;
	ParticleSystem m_system_rightThruster;
	ParticleSystem m_system_leftThrusterDash;
	ParticleSystem m_system_rightThrusterDash;
	SoundEntity m_sound_jetpackThruster;
	SoundEntity m_sound_jetpackDash;

	// Drill
	ParticleSystem m_flamerFlames;
	SoundEntity m_flamerIgnite;
	SoundEntity	m_flamerActive;

	// Animation State Machine
	void onStateMachineTransition(StateMachineModeId from, StateMachineModeId to, StateMachineEvent event) override;

private:
	void _draw(const float4x4& matrix)override;
	void _update(float dt) override;

	void drawTools();
	void initMineralBagParticleSystem();

	void setTeammate(bool state);
	void triggerRightArmAnim(PlayerStateMachine::Animation::Enum anim, float speed, RightArmAnimMode mode);
	void resetRightArmAnim();
	void startGrappling(float3 pos, float3 dir);
	void stopGrappling();
	void lerpToPos(float3 pos);
	void setTargetRotation(Quaternion rotation);

	//Power up timers
	std::bitset<(size_t)PowerupType::LENGTH> m_powerupStates;

	// Event System
	void onEvent(const Event* e);

	/* I_PlayerEvents Interface */
	void onHealthChanged(float previousHealth) override;
	void onBagChanged(int previousBag)  override {}
	void onBankChanged(int previousBank) override {}
	void onDeath() override;
	void onRespawn(float3 position) override;
	void onRegenerate(bool isStarting) override {}
	void onKnockback(float3 knockback) override;

public:
	EnemyPlayer(I_Player* playerInterface, std::wstring name, float3 pos, DirectX::SimpleMath::Quaternion rot, float3 dir, float3 color, float health, bool isTeammate);
	~EnemyPlayer();

	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message) override;

	void initialize(Scene* sc);
};