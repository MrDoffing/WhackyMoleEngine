#pragma once
#include "NetworkUtility.h"
#include "StateMachine.h"

/*- - - - - - MOLE.FBX INFO - - - - - -*/
/*
Bone Name: Root_Spine				Bone ID: 1
Bone Name: Tail_Segment_End			Bone ID: 2
Bone Name: Tail_Segment_Bottom		Bone ID: 3
Bone Name: Tail_Segment_Middle		Bone ID: 4
Bone Name: Tail_Segment_Top			Bone ID: 5
Bone Name: Tail_Segment_Tip			Bone ID: 6
Bone Name: Spine_Bottom				Bone ID: 7
Bone Name: Spine_Middle				Bone ID: 8
Bone Name: Spine_Top				Bone ID: 9
Bone Name: Neck_Bottom				Bone ID: 10
Bone Name: Neck_Top					Bone ID: 11
Bone Name: Head						Bone ID: 12
Bone Name: Hat						Bone ID: 13
Bone Name: Head_Extra				Bone ID: 14
Bone Name: Jaw_Top					Bone ID: 15
Bone Name: Jaw_Top_Tipe				Bone ID: 16
Bone Name: Nose_Bottom				Bone ID: 17
Bone Name: Nose_Top					Bone ID: 18
Bone Name: Tooth_Top				Bone ID: 19
Bone Name: Jaw_Bottom				Bone ID: 20
Bone Name: Eyes.L					Bone ID: 21
Bone Name: Jaw_Support.L			Bone ID: 22
Bone Name: Jaw_Support.R			Bone ID: 23
Bone Name: Eyes.R					Bone ID: 24
Bone Name: Shoulder.L				Bone ID: 25
Bone Name: Arm.L					Bone ID: 26
Bone Name: Forearm.L				Bone ID: 27
Bone Name: Wrist.L					Bone ID: 28
Bone Name: Hand.L					Bone ID: 29
Bone Name: Finger_Pinky_Palm.L		Bone ID: 30
Bone Name: Finger_Pinky_Bottom.L	Bone ID: 31
Bone Name: Finger_Pinky_Middle.L	Bone ID: 32
Bone Name: Finger_Pinky_Top.L		Bone ID: 33
Bone Name: Finger_Ring_Palm.L		Bone ID: 34
Bone Name: Finger_Ring_Bottom.L		Bone ID: 35
Bone Name: Finger_Ring_Middle.L		Bone ID: 36
Bone Name: Finger_Ring_Top.L		Bone ID: 37
Bone Name: Finger_Middle_Palm.L		Bone ID: 38
Bone Name: Finger_Middle_Bottom.L	Bone ID: 39
Bone Name: Finger_Middle_Middle.L	Bone ID: 40
Bone Name: Finger_Middle_Top.L		Bone ID: 41
Bone Name: Finger_Index_Palm.L		Bone ID: 42
Bone Name: Finger_Index_Bottom.L	Bone ID: 43
Bone Name: Finger_Index_Middle.L	Bone ID: 44
Bone Name: Finger_Index_Top.L		Bone ID: 45
Bone Name: Finger_Thumb_Bottom.L	Bone ID: 46
Bone Name: Finger_Thumb_Middle.L	Bone ID: 47
Bone Name: Finger_Thumb_Top.L		Bone ID: 48
Bone Name: Tool.L					Bone ID: 49
Bone Name: Shoulder.R				Bone ID: 50
Bone Name: Arm.R					Bone ID: 51
Bone Name: Forearm.R				Bone ID: 52
Bone Name: Wrist.R					Bone ID: 53
Bone Name: Hand.R					Bone ID: 54
Bone Name: Finger_Pinky_Palm.R		Bone ID: 55
Bone Name: Finger_Pinky_Bottom.R	Bone ID: 56
Bone Name: Finger_Pinky_Middle.R	Bone ID: 57
Bone Name: Finger_Pinky_Top.R		Bone ID: 58
Bone Name: Finger_Ring_Palm.R		Bone ID: 59
Bone Name: Finger_Ring_Bottom.R		Bone ID: 60
Bone Name: Finger_Ring_Middle.R		Bone ID: 61
Bone Name: Finger_Ring_Top.R		Bone ID: 62
Bone Name: Finger_Middle_Palm.R		Bone ID: 63
Bone Name: Finger_Middle_Bottom.R	Bone ID: 64
Bone Name: Finger_Middle_Middle.R	Bone ID: 65
Bone Name: Finger_Middle_Top.R		Bone ID: 66
Bone Name: Finger_Index_Palm.R		Bone ID: 67
Bone Name: Finger_Index_Bottom.R	Bone ID: 68
Bone Name: Finger_Index_Middle.R	Bone ID: 69
Bone Name: Finger_Index_Top.R		Bone ID: 70
Bone Name: Finger_Thumb_Bottom.R	Bone ID: 71
Bone Name: Finger_Thumb_Middle.R	Bone ID: 72
Bone Name: Finger_Thumb_Top.R		Bone ID: 73
Bone Name: Tool.R					Bone ID: 74
Bone Name: Bag						Bone ID: 75
Bone Name: Belly					Bone ID: 76
Bone Name: Hip.L					Bone ID: 77
Bone Name: Thigh.L					Bone ID: 78
Bone Name: Shin.L					Bone ID: 79
Bone Name: Ankle.L					Bone ID: 80
Bone Name: Hip.R					Bone ID: 81
Bone Name: Thigh.R					Bone ID: 82
Bone Name: Shin.R					Bone ID: 83
Bone Name: Ankle.R					Bone ID: 84
Bone Name: FootIK_Controller.L		Bone ID: 85
Bone Name: HeelIK.L					Bone ID: 86
Bone Name: Foot.L					Bone ID: 87
Bone Name: Toes.L					Bone ID: 88
Bone Name: FootIK_Controller.R		Bone ID: 89
Bone Name: HeelIK.R					Bone ID: 90
Bone Name: Foot.R					Bone ID: 91
Bone Name: Toes.R					Bone ID: 92
*/


/*
namespace StateMachine_Player_Event {
	enum Enum : UINT64 {
		// Movement
		NoMovement,				// wasd not pressed, Idle animation
		MediumMovement,			// walking animation, only applicable with controller
		FullMovement,			// Running animation, only applicable with wasd or max controller stick
		// Common
		OnDeath,
		OnRespawn,
		OnDamage,
		OnJumping,
		OnFalling,
		OnLanding,
		OnMushroomEating,
		Finished,				// animation is finished
		//ToolSwitch
		OnWeaponSwitchL,		//Meele and throwable
		OnWeaponSwitchR,		//Movement
		OnWeaponSwitchBoth,		//When switching tool in lobby
		//Pickaxe
		OnPickaxeMining,
		OnPickaxeBedrock,
		OnLobbyPickaxe,
		//Spade
		OnSpadeMining,
		OnSpadeBedrock,
		OnLobbySpade,
		//Bomb
		OnBombThrowing,
		OnLobbyBomb,
		//Firework
		OnFireworkThrowing,
		OnLobbyFirework,
		//Jetpack
		OnJetpack,				// jetpack is active
		OnJetpackRelease,		// release jetpack
		OnLobbyJetpack,
		//Grapple
		OnGrapple,				// grappling hook is active
		OnGrappleRelease,		// release grappling
		OnLobbyGrapple,
		//Emotes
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
};*/

//Need to match with NetworkUtility::AnimationEvent::AnimationType
/*
namespace StateMachine_Player_ModeId {
	enum Enum : UINT64 {
		Error,
		//Movement
		Idle,
		Run,
		Walk,
		//Common
		Damaged,
		Fall,
		Land,
		JumpStart,
		JumpMiddle,
		JumpEnd,
		Death,
		Respawn,
		Eating,
		//ToolSwitch
		SwitchL,
		SwitchR,
		SwitchBoth,
		//Pickaxe
		Pickaxe,
		PickaxeBedrock,
		LobbyPickaxe,
		//Spade
		Spade,
		SpadeBedrock,
		LobbySpade,
		//Bomb
		Bomb,
		LobbyBomb,
		//Firework
		Firework,
		LobbyFirework,
		//Jetpack
		Jetpack,
		LobbyJetpack,
		//Grapple
		Grapple,
		LobbyGrapple,
		//Emotes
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
};*/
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
/*
	void setupAnimationStateMachine() {
		std::array<StateMachine_PlayerAnimationData, StateMachine_Player_ModeId::LENGTH> modesData;
		modesData[StateMachine_Player_ModeId::Error] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f);
		//Movement - walking is only for controller
		modesData[StateMachine_Player_ModeId::Idle] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Idle, 1.f);
		modesData[StateMachine_Player_ModeId::Walk] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Walking, 1.f);
		modesData[StateMachine_Player_ModeId::Run] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Running, 1.f);
		//Common
		modesData[StateMachine_Player_ModeId::JumpStart] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Jump_Start, 1.f);
		modesData[StateMachine_Player_ModeId::JumpMiddle] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Jump_Middle, 1.f);
		modesData[StateMachine_Player_ModeId::JumpEnd] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Jump_End, 1.f);
		modesData[StateMachine_Player_ModeId::Fall] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Falling, 1.f);
		modesData[StateMachine_Player_ModeId::Land] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f);	// doesn't exist yet
		modesData[StateMachine_Player_ModeId::Death] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Death, 0.8f);
		modesData[StateMachine_Player_ModeId::Damaged] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Damage, 1.f);
		modesData[StateMachine_Player_ModeId::Respawn] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Respawn, 1.f);
		//ToolSwitch - for switching in lobby and when we want to play an emote, it's best done without any tools
		modesData[StateMachine_Player_ModeId::SwitchL] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Weapon_Switch_L, 1.f);
		modesData[StateMachine_Player_ModeId::SwitchR] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Weapon_Switch_R, 1.f);
		modesData[StateMachine_Player_ModeId::SwitchBoth] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Weapon_Switch_Both, 1.f);	
		//Pickaxe
		modesData[StateMachine_Player_ModeId::Pickaxe] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Pickaxe_Mining, 1.f);
		modesData[StateMachine_Player_ModeId::PickaxeBedrock] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Pickaxe_Bedrock, 1.f);
		modesData[StateMachine_Player_ModeId::LobbyPickaxe] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Pickaxe_Lobby, 1.f);
		//Spade
		modesData[StateMachine_Player_ModeId::Spade] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Spade_Mining, 1.f);
		modesData[StateMachine_Player_ModeId::SpadeBedrock] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Spade_Bedrock, 1.f);
		modesData[StateMachine_Player_ModeId::LobbySpade] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Spade_Lobby, 1.f);
		//Bomb
		modesData[StateMachine_Player_ModeId::Bomb] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Bomb_Throwing, 1.f);
		modesData[StateMachine_Player_ModeId::LobbyBomb] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Bomb_Lobby, 1.f);
		//Firework
		modesData[StateMachine_Player_ModeId::Firework] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Firework_Throwing, 1.f);
		modesData[StateMachine_Player_ModeId::LobbyFirework] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Firework_Lobby, 1.f);
		//Jetpack
		modesData[StateMachine_Player_ModeId::Jetpack] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f);	// doesn't exist yet
		modesData[StateMachine_Player_ModeId::LobbyJetpack] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f); // doesn't exist yet
		//Grapple
		modesData[StateMachine_Player_ModeId::Grapple] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Grappling, 1.f);
		modesData[StateMachine_Player_ModeId::LobbyGrapple] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Grapple_Lobby, 1.f);
		//Emotes
		modesData[StateMachine_Player_ModeId::Emote0] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Dance, 1.f);
		modesData[StateMachine_Player_ModeId::Emote1] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Cute, 1.f);
		modesData[StateMachine_Player_ModeId::Emote2] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Laugh, 1.f);
		modesData[StateMachine_Player_ModeId::Emote3] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Nose_Scratch, 1.f);
		modesData[StateMachine_Player_ModeId::Emote4] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Search, 1.f);
		modesData[StateMachine_Player_ModeId::Emote5] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Sinister, 1.f);
		modesData[StateMachine_Player_ModeId::Emote6] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Suprised, 1.f); 
		modesData[StateMachine_Player_ModeId::Emote7] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Emote_Wave, 1.f); 
		modesData[StateMachine_Player_ModeId::Emote8] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f); // doesn't exist yet
		modesData[StateMachine_Player_ModeId::Emote9] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::T_Pose, 1.f); // doesn't exist yet
		for (const auto& data : modesData)
			StateMachine::addMode(data);

	*/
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
		// Movement
		StateMachine::addTransition(StateMachine_Player_ModeId::Walk, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::FullMovement);
		StateMachine::addTransition(StateMachine_Player_ModeId::Idle, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::FullMovement);
		StateMachine::addTransition(StateMachine_Player_ModeId::Idle, StateMachine_Player_ModeId::Walk, StateMachine_Player_Event::MediumMovement);
		StateMachine::addTransition(StateMachine_Player_ModeId::Run, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::NoMovement);
		StateMachine::addTransition(StateMachine_Player_ModeId::Idle, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished); // Idle Looping
		StateMachine::addTransition(StateMachine_Player_ModeId::Run, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::Finished); // Run Looping
		StateMachine::addTransition(StateMachine_Player_ModeId::Walk, StateMachine_Player_ModeId::Walk, StateMachine_Player_Event::Finished); // Walk Looping
		// Movement -> Jumping
		StateMachine::addTransition(group_movement, StateMachine_Player_ModeId::JumpStart, StateMachine_Player_Event::OnJumping);
		StateMachine::addTransition(group_movement, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::OnFalling);
		// Jumping transitions
		StateMachine::addTransition(StateMachine_Player_ModeId::JumpStart, StateMachine_Player_ModeId::JumpMiddle, StateMachine_Player_Event::Finished);
		StateMachine::addTransition(StateMachine_Player_ModeId::JumpMiddle, StateMachine_Player_ModeId::JumpEnd, StateMachine_Player_Event::OnLanding);
		StateMachine::addTransition(StateMachine_Player_ModeId::JumpStart, StateMachine_Player_ModeId::JumpEnd, StateMachine_Player_Event::OnLanding);
		StateMachine::addTransition(StateMachine_Player_ModeId::JumpEnd, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
		StateMachine::addTransition(StateMachine_Player_ModeId::JumpMiddle, StateMachine_Player_ModeId::JumpMiddle, StateMachine_Player_Event::Finished); // jump in air Looping
		// Falling transitions
		StateMachine::addTransition(StateMachine_Player_ModeId::Fall, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::Finished); // jump in air Looping
		StateMachine::addTransition(StateMachine_Player_ModeId::Fall, StateMachine_Player_ModeId::Land, StateMachine_Player_Event::OnLanding);
		// Death
		StateMachine::addTransition(group_all, StateMachine_Player_ModeId::Death, StateMachine_Player_Event::OnDeath);
		StateMachine::addTransition(StateMachine_Player_ModeId::Death, StateMachine_Player_ModeId::Respawn, StateMachine_Player_Event::OnRespawn);
		// Take Damage
		StateMachine::addTransition(group_all - StateMachine_Player_ModeId::Death, StateMachine_Player_ModeId::Damaged, StateMachine_Player_Event::OnDamage);
		StateMachine::addTransition(StateMachine_Player_ModeId::Damaged, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
		// Grapple
		StateMachine::addTransition(group_all - StateMachine_Player_ModeId::Death - StateMachine_Player_ModeId::Damaged - StateMachine_Player_ModeId::Grapple, StateMachine_Player_ModeId::Grapple, StateMachine_Player_Event::OnGrapple);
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
		StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::Walk, StateMachine_Player_Event::MediumMovement);
		StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::FullMovement);
		StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::JumpStart, StateMachine_Player_Event::OnJumping);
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