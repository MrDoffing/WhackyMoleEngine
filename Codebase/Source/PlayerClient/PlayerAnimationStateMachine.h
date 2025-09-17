#pragma once
#include "NetworkUtility.h"
#include "StateMachine.h"

namespace StateMachine_Player_Event {
	enum Enum : UINT64 {
		OnDeath,
		OnRespawn,
		OnDamage,
		NoMovement, // wasd not pressed
		AnyMovement, // any of wasd pressed
		OnGrapple, // grappling hook is active
		OnGrappleRelease, // release grappling
		OnJump,
		OnFalling,
		OnLanding,
		Finished, // animation is finished
		OnEmote0,
		OnEmote1,
		OnEmote2,
		OnEmote3,
		OnEmote4,
		OnEmote5,
		OnEmote6,
		OnEmote7,
		OnEmote8,
		OnEmote9,
		LENGTH
	};
};
namespace StateMachine_Player_ModeId {
	enum Enum : UINT64 {
		Idle,
		Run,
		JumpStart,
		Fall,
		Land,
		Die,
		TakeDamage,
		Grapple,
		Emote0,
		Emote1,
		Emote2,
		Emote3,
		Emote4,
		Emote5,
		Emote6,
		Emote7,
		Emote8,
		Emote9,

		LENGTH
	};
};

struct StateMachine_PlayerAnimationData {
	NetShared::AnimationEvent::AnimationType m_animationType;
	float m_animationSpeed = 1.f;
};

class PlayerAnimationStateMachine : public StateMachine<StateMachine_PlayerAnimationData>
{
protected:
	bool m_stateMachine_isOngoing = false;

	void setupAnimationStateMachine() {
		std::array<StateMachine_PlayerAnimationData, StateMachine_Player_ModeId::LENGTH> modesData;
		modesData[StateMachine_Player_ModeId::Idle] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Idle, 1.f);
		modesData[StateMachine_Player_ModeId::Run] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Running, 1.f);
		modesData[StateMachine_Player_ModeId::JumpStart] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Jump_Start, 1.f);
		modesData[StateMachine_Player_ModeId::Fall] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Falling, 1.f);
		modesData[StateMachine_Player_ModeId::Land] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Jump_End, 1.f);
		modesData[StateMachine_Player_ModeId::Die] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Death, 0.8f);
		modesData[StateMachine_Player_ModeId::TakeDamage] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Damage, 1.f);
		modesData[StateMachine_Player_ModeId::Grapple] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Grappling, 1.f);
		modesData[StateMachine_Player_ModeId::Emote0] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Dance, 1.f);
		modesData[StateMachine_Player_ModeId::Emote1] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Cute, 1.f);
		modesData[StateMachine_Player_ModeId::Emote2] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Laugh, 1.f);
		modesData[StateMachine_Player_ModeId::Emote3] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Nose_Scratch, 1.f);
		modesData[StateMachine_Player_ModeId::Emote4] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Search, 1.f);
		modesData[StateMachine_Player_ModeId::Emote5] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Sinister, 1.f);
		modesData[StateMachine_Player_ModeId::Emote6] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Suprised, 1.f); // unused
		modesData[StateMachine_Player_ModeId::Emote7] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Wave, 1.f); // unused
		modesData[StateMachine_Player_ModeId::Emote8] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f); // unused
		modesData[StateMachine_Player_ModeId::Emote9] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f); // unused
		for (const auto& data : modesData)
			StateMachine::addMode(data);

		StateMachineGroup group_movement = StateMachineGroup() + StateMachine_Player_ModeId::Idle + StateMachine_Player_ModeId::Run;
		StateMachineGroup group_all;
		for (size_t i = 0; i < StateMachine_Player_ModeId::LENGTH; i++)
			group_all += i;
		StateMachineGroup group_emotes;
		for (size_t i = StateMachine_Player_ModeId::Emote0; i <= StateMachine_Player_ModeId::Emote9; i++)
			group_emotes += i;

		// Movement
		StateMachine::addTransition(StateMachine_Player_ModeId::Idle, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::AnyMovement);
		StateMachine::addTransition(StateMachine_Player_ModeId::Run, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::NoMovement);
		StateMachine::addTransition(StateMachine_Player_ModeId::Idle, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished); // Idle Looping
		StateMachine::addTransition(StateMachine_Player_ModeId::Run, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::Finished); // Run Looping
		// Movement -> Jumping
		StateMachine::addTransition(group_movement, StateMachine_Player_ModeId::JumpStart, StateMachine_Player_Event::OnJump);
		StateMachine::addTransition(group_movement, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::OnFalling);
		// Jumping transitions
		StateMachine::addTransition(StateMachine_Player_ModeId::JumpStart, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::Finished);
		StateMachine::addTransition(StateMachine_Player_ModeId::Fall, StateMachine_Player_ModeId::Land, StateMachine_Player_Event::OnLanding);
		StateMachine::addTransition(StateMachine_Player_ModeId::JumpStart, StateMachine_Player_ModeId::Land, StateMachine_Player_Event::OnLanding);
		StateMachine::addTransition(StateMachine_Player_ModeId::Land, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
		StateMachine::addTransition(StateMachine_Player_ModeId::Fall, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::Finished); // Fall Looping
		// Death
		StateMachine::addTransition(group_all, StateMachine_Player_ModeId::Die, StateMachine_Player_Event::OnDeath);
		StateMachine::addTransition(StateMachine_Player_ModeId::Die, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::OnRespawn);
		// Take Damage
		StateMachine::addTransition(group_all - StateMachine_Player_ModeId::Die, StateMachine_Player_ModeId::TakeDamage, StateMachine_Player_Event::OnDamage);
		StateMachine::addTransition(StateMachine_Player_ModeId::TakeDamage, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
		// Grapple
		StateMachine::addTransition(group_all - StateMachine_Player_ModeId::Die - StateMachine_Player_ModeId::TakeDamage - StateMachine_Player_ModeId::Grapple, StateMachine_Player_ModeId::Grapple, StateMachine_Player_Event::OnGrapple);
		StateMachine::addTransition(StateMachine_Player_ModeId::Grapple, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::OnGrappleRelease); // Grapple Looping
		StateMachine::addTransition(StateMachine_Player_ModeId::Grapple, StateMachine_Player_ModeId::Grapple, StateMachine_Player_Event::Finished); // Grapple Looping
		// Emote
		std::array<bool, StateMachine_Player_ModeId::LENGTH> emoteIsLooping;
		emoteIsLooping[StateMachine_Player_ModeId::Emote0] = true; // Dance emote shall loop
		for (size_t i = StateMachine_Player_ModeId::Emote0; i <= StateMachine_Player_ModeId::Emote9; i++) {
			UINT64 emoteIdx = i - StateMachine_Player_ModeId::Emote0;
			StateMachine_Player_Event::Enum onEmoteI = StateMachine_Player_Event::Enum(StateMachine_Player_Event::OnEmote0 + emoteIdx);
			StateMachine_Player_ModeId::Enum modeEmoteI = StateMachine_Player_ModeId::Enum(i);
			StateMachine::addTransition(group_emotes + StateMachine_Player_ModeId::Idle, modeEmoteI, onEmoteI);
			if (emoteIsLooping[i]) {
				StateMachine::addTransition(modeEmoteI, modeEmoteI, StateMachine_Player_Event::Finished); // Emote looping
			}
			else {
				StateMachine::addTransition(modeEmoteI, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
			}
		}
		StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::AnyMovement);
		StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::JumpStart, StateMachine_Player_Event::OnJump);
		StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::OnFalling);
	}
	void updatePlayerAnimationStateMachine(bool animationIsOngoing) {
		if (m_stateMachine_isOngoing != animationIsOngoing) {
			m_stateMachine_isOngoing = animationIsOngoing;
			if (!m_stateMachine_isOngoing) {
				StateMachine::triggerEvent(StateMachine_Player_Event::Finished);
			}
		}
	}
public:
	PlayerAnimationStateMachine() {
		setupAnimationStateMachine();
	}
};