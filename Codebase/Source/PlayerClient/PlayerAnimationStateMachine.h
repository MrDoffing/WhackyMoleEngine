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

namespace PlayerStateMachine {
	// Need to match how they are stored in the mole.fbx?
	namespace Animation {
		enum Enum : uint32_t
		{
			T_Pose,					// 0
			Idle,					// 1
			Running,				// 2
			Walking,				// 3
			Jumping,				// 4
			Damage,					// 5
			Grappling,				// 6
			Hanging,				// 7
			Falling,				// 8
			Pickaxe_Mining,			// 9
			Spade_Mining,			// 10
			Bomb_Throwing,			// 11
			Firework_Throwing,		// 12
			Mushroom_Eating,		// 13
			Weapon_Switch_L,		// 14
			Weapon_Switch_R,		// 15
			Respawn,				// 16
			Pickaxe_Bedrock,		// 17
			Spade_Bedrock,			// 18
			Emote_Nose_Scratch,		// 19
			Emote_Wave,				// 20
			Emote_Suprised,			// 21
			Emote_Sinister,			// 22
			Death,					// 23
			Emote_Search,			// 24
			Emote_Cute,				// 25
			Emote_Dance,			// 26
			Emote_Laugh,			// 27
			Pickaxe_Lobby,			// 28
			Spade_Lobby,			// 29
			Grapple_Lobby,			// 30
			Bomb_Lobby,				// 31
			Firework_Lobby,			// 32
			Jump_Start,				// 33
			Jump_Middle,			// 34
			Jump_End,				// 35
			Weapon_Switch_Both,		// 36
			Bomb_Reload,			// 37
			Pickaxe_Holding,		// 38
			Bomb_Holding,			// 39
			LENGTH
		};
	}

	namespace EventId {
		enum Enum : uint32_t {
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
			OnBombReload,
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
			OnGrappleHanging,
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
	}

	namespace ModeId {
		enum Enum : uint32_t {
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
			PickaxeMining,
			PickaxeMiningBedrock,
			PickaxeHolding,
			LobbyPickaxe,
			//Spade
			Spade,
			SpadeBedrock,
			LobbySpade,
			//Bomb
			BombHolding,
			BombRealoding,
			BombThrowing,
			LobbyBomb,
			//Firework
			Firework,
			LobbyFirework,
			//Jetpack
			Jetpack,
			LobbyJetpack,
			//Grapple
			Grapple,
			GrappleHanging,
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
			modesData[ModeId::Error] = AnimationData(PlayerStateMachine::Animation::T_Pose, 1.f);
			//Movement - walking is only for controller
			modesData[ModeId::Idle] = AnimationData(PlayerStateMachine::Animation::Idle, 1.f);
			modesData[ModeId::Walk] = AnimationData(PlayerStateMachine::Animation::Walking, 1.f);
			modesData[ModeId::Run] = AnimationData(PlayerStateMachine::Animation::Running, 1.f);
			//Common
			modesData[ModeId::JumpStart] = AnimationData(PlayerStateMachine::Animation::Jump_Start, 1.f);
			modesData[ModeId::JumpMiddle] = AnimationData(PlayerStateMachine::Animation::Jump_Middle, 1.f);
			modesData[ModeId::JumpEnd] = AnimationData(PlayerStateMachine::Animation::Jump_End, 1.f);
			modesData[ModeId::Fall] = AnimationData(PlayerStateMachine::Animation::Falling, 1.f);					
			modesData[ModeId::Land] = AnimationData(PlayerStateMachine::Animation::Jump_End, 1.f);					// doesn't exist yet
			modesData[ModeId::Death] = AnimationData(PlayerStateMachine::Animation::Death, 0.8f);
			modesData[ModeId::Damaged] = AnimationData(PlayerStateMachine::Animation::Damage, 1.f);
			modesData[ModeId::Respawn] = AnimationData(PlayerStateMachine::Animation::Respawn, 1.f);
			//ToolSwitch - for switching in lobby and when we want to play an emote, it's best done without any tools
			modesData[ModeId::SwitchL] = AnimationData(PlayerStateMachine::Animation::Weapon_Switch_L, 1.f);
			modesData[ModeId::SwitchR] = AnimationData(PlayerStateMachine::Animation::Weapon_Switch_R, 1.f);
			modesData[ModeId::SwitchBoth] = AnimationData(PlayerStateMachine::Animation::Weapon_Switch_Both, 1.f);
			//Pickaxe
			modesData[ModeId::PickaxeMining] = AnimationData(PlayerStateMachine::Animation::Pickaxe_Mining, 1.f);
			modesData[ModeId::PickaxeMiningBedrock] = AnimationData(PlayerStateMachine::Animation::Pickaxe_Bedrock, 1.f);
			modesData[ModeId::PickaxeHolding] = AnimationData(PlayerStateMachine::Animation::Pickaxe_Holding, 1.f);
			modesData[ModeId::LobbyPickaxe] = AnimationData(PlayerStateMachine::Animation::Pickaxe_Lobby, 1.f);	
			//Spade
			modesData[ModeId::Spade] = AnimationData(PlayerStateMachine::Animation::Spade_Mining, 1.f);				// doesn't exist yet
			modesData[ModeId::SpadeBedrock] = AnimationData(PlayerStateMachine::Animation::Spade_Bedrock, 1.f);		// doesn't exist yet
			modesData[ModeId::LobbySpade] = AnimationData(PlayerStateMachine::Animation::Spade_Lobby, 1.f);			// doesn't exist yet
			//Bomb
			modesData[ModeId::BombThrowing] = AnimationData(PlayerStateMachine::Animation::Bomb_Throwing, 1.f);
			modesData[ModeId::BombHolding] = AnimationData(PlayerStateMachine::Animation::Bomb_Holding, 1.f);
			modesData[ModeId::BombRealoding] = AnimationData(PlayerStateMachine::Animation::Bomb_Reload, 1.f);
			modesData[ModeId::LobbyBomb] = AnimationData(PlayerStateMachine::Animation::Bomb_Lobby, 1.f);			// doesn't exist yet
			//Firework
			modesData[ModeId::Firework] = AnimationData(PlayerStateMachine::Animation::Firework_Throwing, 1.f);		// doesn't exist yet
			modesData[ModeId::LobbyFirework] = AnimationData(PlayerStateMachine::Animation::Firework_Lobby, 1.f);	// doesn't exist yet
			//Jetpack
			modesData[ModeId::Jetpack] = AnimationData(PlayerStateMachine::Animation::T_Pose, 1.f);					// doesn't exist yet
			modesData[ModeId::LobbyJetpack] = AnimationData(PlayerStateMachine::Animation::T_Pose, 1.f);			// doesn't exist yet
			//Grapple
			modesData[ModeId::Grapple] = AnimationData(PlayerStateMachine::Animation::Grappling, 1.f);				
			modesData[ModeId::GrappleHanging] = AnimationData(PlayerStateMachine::Animation::Hanging, 1.f);			
			modesData[ModeId::LobbyGrapple] = AnimationData(PlayerStateMachine::Animation::Grapple_Lobby, 1.f);		// doesn't exist yet
			//Emotes
			modesData[ModeId::Emote0] = AnimationData(PlayerStateMachine::Animation::Emote_Dance, 1.f);				// doesn't exist yet
			modesData[ModeId::Emote1] = AnimationData(PlayerStateMachine::Animation::Emote_Cute, 1.f);				
			modesData[ModeId::Emote2] = AnimationData(PlayerStateMachine::Animation::Emote_Laugh, 1.f);				// doesn't exist yet
			modesData[ModeId::Emote3] = AnimationData(PlayerStateMachine::Animation::Emote_Nose_Scratch, 1.f);		// doesn't exist yet
			modesData[ModeId::Emote4] = AnimationData(PlayerStateMachine::Animation::Emote_Search, 1.f);			// doesn't exist yet
			modesData[ModeId::Emote5] = AnimationData(PlayerStateMachine::Animation::Emote_Sinister, 1.f);			// doesn't exist yet
			modesData[ModeId::Emote6] = AnimationData(PlayerStateMachine::Animation::Emote_Suprised, 1.f); 			
			modesData[ModeId::Emote7] = AnimationData(PlayerStateMachine::Animation::Emote_Wave, 1.f); 				// doesn't exist yet
			modesData[ModeId::Emote8] = AnimationData(PlayerStateMachine::Animation::T_Pose, 1.f);					// doesn't exist yet
			modesData[ModeId::Emote9] = AnimationData(PlayerStateMachine::Animation::T_Pose, 1.f);					// doesn't exist yet
			for (const auto& data : modesData)
				StateMachine::addMode(data);

			StateMachineGroup group_movement = StateMachineGroup() + ModeId::Idle + ModeId::Walk + ModeId::Run;
			StateMachineGroup group_all;
			for (size_t i = 0; i < ModeId::LENGTH; i++)
				group_all += i;
			StateMachineGroup group_emotes;
			for (size_t i = ModeId::Emote0; i <= ModeId::Emote9; i++)
				group_emotes += i;

			// Movement
			StateMachine::addTransition(ModeId::Walk, ModeId::Run, EventId::FullMovement);
			StateMachine::addTransition(ModeId::Idle, ModeId::Run, EventId::FullMovement);
			StateMachine::addTransition(ModeId::Run, ModeId::Idle, EventId::NoMovement);
			StateMachine::addTransition(ModeId::Idle, ModeId::Idle, EventId::Finished);		// Idle Looping
			StateMachine::addTransition(ModeId::Run, ModeId::Run, EventId::Finished);		// Run Looping
			StateMachine::addTransition(ModeId::Walk, ModeId::Walk, EventId::Finished);		// Walk Looping
			// Movement -> Jumping
			StateMachine::addTransition(group_movement, ModeId::JumpStart, EventId::OnJumping);
			StateMachine::addTransition(group_movement, ModeId::Fall, EventId::OnFalling);
			// Jumping transitions
			StateMachine::addTransition(ModeId::JumpStart, ModeId::JumpMiddle, EventId::Finished);
			StateMachine::addTransition(ModeId::JumpMiddle, ModeId::JumpMiddle, EventId::Finished); // jump in air Looping
			StateMachine::addTransition(ModeId::JumpMiddle, ModeId::JumpEnd, EventId::OnLanding);
			StateMachine::addTransition(ModeId::JumpStart, ModeId::JumpEnd, EventId::OnLanding);
			StateMachine::addTransition(ModeId::JumpEnd, ModeId::Idle, EventId::Finished);
			// Falling transitions
			StateMachine::addTransition(ModeId::Fall, ModeId::Fall, EventId::Finished);				// in air Looping
			StateMachine::addTransition(ModeId::Fall, ModeId::Land, EventId::OnLanding);
			// Death
			StateMachine::addTransition(group_all, ModeId::Death, EventId::OnDeath);
			StateMachine::addTransition(ModeId::Death, ModeId::Respawn, EventId::OnRespawn);
			// Take Damage
			StateMachine::addTransition(group_all - ModeId::Death, ModeId::Damaged, EventId::OnDamage);
			StateMachine::addTransition(ModeId::Damaged, ModeId::Idle, EventId::Finished);
			// Grapple
			StateMachine::addTransition(group_all - ModeId::Death - ModeId::Damaged - ModeId::Grapple, ModeId::Grapple, EventId::OnGrapple);
			StateMachine::addTransition(ModeId::Grapple, ModeId::Idle, EventId::OnGrappleRelease);
			StateMachine::addTransition(ModeId::Grapple, ModeId::Grapple, EventId::Finished); // Grapple Looping
			StateMachine::addTransition(ModeId::Grapple, ModeId::GrappleHanging, EventId::OnGrappleHanging);
			StateMachine::addTransition(ModeId::GrappleHanging, ModeId::GrappleHanging, EventId::Finished); // Grapple hanging Looping
			StateMachine::addTransition(ModeId::GrappleHanging, ModeId::Fall, EventId::OnFalling);
			StateMachine::addTransition(ModeId::Grapple, ModeId::Fall, EventId::OnFalling);
			// Bomb
			StateMachine::addTransition(group_all - ModeId::Death - ModeId::BombThrowing, ModeId::BombThrowing, EventId::OnBombThrowing);
			StateMachine::addTransition(ModeId::BombThrowing, ModeId::BombRealoding, EventId::OnBombReload);
			StateMachine::addTransition(ModeId::BombRealoding, ModeId::BombHolding, EventId::Finished);
			StateMachine::addTransition(ModeId::BombHolding, ModeId::BombHolding, EventId::Finished);		//Loop still holding bomb
			// Pickaxe
			StateMachine::addTransition(group_all - ModeId::Death - ModeId::PickaxeMining - ModeId::PickaxeMiningBedrock, ModeId::PickaxeMining, EventId::OnPickaxeMining);
			StateMachine::addTransition(group_all - ModeId::Death - ModeId::PickaxeMining - ModeId::PickaxeMiningBedrock, ModeId::PickaxeMiningBedrock, EventId::OnPickaxeMining);
			StateMachine::addTransition(ModeId::PickaxeMining, ModeId::PickaxeHolding, EventId::Finished);
			StateMachine::addTransition(ModeId::PickaxeMiningBedrock, ModeId::PickaxeHolding, EventId::Finished);
			StateMachine::addTransition(ModeId::PickaxeHolding, ModeId::PickaxeHolding, EventId::Finished);		//Loop still holding pickaxe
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
			StateMachine::addTransition(group_emotes, ModeId::Walk, EventId::MediumMovement);
			StateMachine::addTransition(group_emotes, ModeId::Run, EventId::FullMovement);
			StateMachine::addTransition(group_emotes, ModeId::JumpStart, EventId::OnJumping);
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
} 
