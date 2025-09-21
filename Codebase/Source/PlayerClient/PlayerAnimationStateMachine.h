#pragma once
#include "NetworkUtility.h"
#include "StateMachine.h"

namespace PlayerStateMachine {

	namespace Animation {
		enum Enum : uint32_t
		{
			OTPose,
			Die,
			Falling,
			Grapple,
			Idle,
			IdleNoseScratch,
			Jump,
			Landing,
			JumpStart,
			Dig,
			No,
			Yes,
			Pose,
			Sprint,
			TakeDamage,
			Wave,
			Dance,
			Throw,
			Deposit,
			LENGTH
		};
	}

	namespace EventId {
		enum Enum : uint32_t {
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
	}

	namespace ModeId {
		enum Enum : uint32_t {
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
	}

	struct AnimationData {
		PlayerStateMachine::Animation::Enum m_animationType;
		float m_animationSpeed = 1.f;
	};

	class AnimationStateMachine : public StateMachine<AnimationData>
	{
	protected:
		bool m_stateMachine_isOngoing = false;

		void setupAnimationStateMachine() {
			std::array<AnimationData, ModeId::LENGTH> modesData;
			modesData[ModeId::Idle] = AnimationData(PlayerStateMachine::Animation::Idle, 1.f);
			modesData[ModeId::Run] = AnimationData(PlayerStateMachine::Animation::Sprint, 1.f);
			modesData[ModeId::JumpStart] = AnimationData(PlayerStateMachine::Animation::JumpStart, 1.f);
			modesData[ModeId::Fall] = AnimationData(PlayerStateMachine::Animation::Falling, 1.f);
			modesData[ModeId::Land] = AnimationData(PlayerStateMachine::Animation::Landing, 1.f);
			modesData[ModeId::Die] = AnimationData(PlayerStateMachine::Animation::Die, 0.8f);
			modesData[ModeId::TakeDamage] = AnimationData(PlayerStateMachine::Animation::TakeDamage, 1.f);
			modesData[ModeId::Grapple] = AnimationData(PlayerStateMachine::Animation::Grapple, 1.f);
			modesData[ModeId::Emote0] = AnimationData(PlayerStateMachine::Animation::Dance, 1.f);
			modesData[ModeId::Emote1] = AnimationData(PlayerStateMachine::Animation::Pose, 1.f);
			modesData[ModeId::Emote2] = AnimationData(PlayerStateMachine::Animation::IdleNoseScratch, 1.f);
			modesData[ModeId::Emote3] = AnimationData(PlayerStateMachine::Animation::Yes, 1.f);
			modesData[ModeId::Emote4] = AnimationData(PlayerStateMachine::Animation::No, 1.f);
			modesData[ModeId::Emote5] = AnimationData(PlayerStateMachine::Animation::Wave, 1.f);
			modesData[ModeId::Emote6] = AnimationData(PlayerStateMachine::Animation::OTPose, 1.f); // unused
			modesData[ModeId::Emote7] = AnimationData(PlayerStateMachine::Animation::OTPose, 1.f); // unused
			modesData[ModeId::Emote8] = AnimationData(PlayerStateMachine::Animation::OTPose, 1.f); // unused
			modesData[ModeId::Emote9] = AnimationData(PlayerStateMachine::Animation::OTPose, 1.f); // unused
			for (const auto& data : modesData)
				StateMachine::addMode(data);

			StateMachineGroup group_movement = StateMachineGroup() + ModeId::Idle + ModeId::Run;
			StateMachineGroup group_all;
			for (size_t i = 0; i < ModeId::LENGTH; i++)
				group_all += i;
			StateMachineGroup group_emotes;
			for (size_t i = ModeId::Emote0; i <= ModeId::Emote9; i++)
				group_emotes += i;

			// Movement
			StateMachine::addTransition(ModeId::Idle, ModeId::Run, EventId::AnyMovement);
			StateMachine::addTransition(ModeId::Run, ModeId::Idle, EventId::NoMovement);
			StateMachine::addTransition(ModeId::Idle, ModeId::Idle, EventId::Finished); // Idle Looping
			StateMachine::addTransition(ModeId::Run, ModeId::Run, EventId::Finished); // Run Looping
			// Movement -> Jumping
			StateMachine::addTransition(group_movement, ModeId::JumpStart, EventId::OnJump);
			StateMachine::addTransition(group_movement, ModeId::Fall, EventId::OnFalling);
			// Jumping transitions
			StateMachine::addTransition(ModeId::JumpStart, ModeId::Fall, EventId::Finished);
			StateMachine::addTransition(ModeId::Fall, ModeId::Land, EventId::OnLanding);
			StateMachine::addTransition(ModeId::JumpStart, ModeId::Land, EventId::OnLanding);
			StateMachine::addTransition(ModeId::Land, ModeId::Idle, EventId::Finished);
			StateMachine::addTransition(ModeId::Fall, ModeId::Fall, EventId::Finished); // Fall Looping
			// Death
			StateMachine::addTransition(group_all, ModeId::Die, EventId::OnDeath);
			StateMachine::addTransition(ModeId::Die, ModeId::Idle, EventId::OnRespawn);
			// Take Damage
			StateMachine::addTransition(group_all - ModeId::Die, ModeId::TakeDamage, EventId::OnDamage);
			StateMachine::addTransition(ModeId::TakeDamage, ModeId::Idle, EventId::Finished);
			// Grapple
			StateMachine::addTransition(group_all - ModeId::Die - ModeId::TakeDamage - ModeId::Grapple, ModeId::Grapple, EventId::OnGrapple);
			StateMachine::addTransition(ModeId::Grapple, ModeId::Idle, EventId::OnGrappleRelease); // Grapple Looping
			StateMachine::addTransition(ModeId::Grapple, ModeId::Grapple, EventId::Finished); // Grapple Looping
			// Emote
			std::array<bool, ModeId::LENGTH> emoteIsLooping;
			emoteIsLooping[ModeId::Emote0] = true; // Dance emote shall loop
			for (size_t i = ModeId::Emote0; i <= ModeId::Emote9; i++) {
				UINT64 emoteIdx = i - ModeId::Emote0;
				EventId::Enum onEmoteI = EventId::Enum(EventId::OnEmote0 + emoteIdx);
				ModeId::Enum modeEmoteI = ModeId::Enum(i);
				StateMachine::addTransition(group_emotes + ModeId::Idle, modeEmoteI, onEmoteI);
				if (emoteIsLooping[i]) {
					StateMachine::addTransition(modeEmoteI, modeEmoteI, EventId::Finished); // Emote looping
				}
				else {
					StateMachine::addTransition(modeEmoteI, ModeId::Idle, EventId::Finished);
				}
			}
			StateMachine::addTransition(group_emotes, ModeId::Run, EventId::AnyMovement);
			StateMachine::addTransition(group_emotes, ModeId::JumpStart, EventId::OnJump);
			StateMachine::addTransition(group_emotes, ModeId::Fall, EventId::OnFalling);
		}
		void updatePlayerAnimationStateMachine(bool animationIsOngoing) {
			if (m_stateMachine_isOngoing != animationIsOngoing) {
				m_stateMachine_isOngoing = animationIsOngoing;
				if (!m_stateMachine_isOngoing) {
					StateMachine::triggerEvent(EventId::Finished);
				}
			}
		}
	public:
		AnimationStateMachine() {
			setupAnimationStateMachine();
		}
	};

} // namespace PlayerStateMachine