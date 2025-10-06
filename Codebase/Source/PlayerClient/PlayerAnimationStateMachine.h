#pragma once
#include "NetworkUtility.h"
#include "StateMachine.h"

/*- - - - - - MOLE.FBX INFO - - - - - -*/
/*
Bone Name: Root_Spine				Bone Index: 1
Bone Name: Tail_Segment_End			Bone Index: 2
Bone Name: Tail_Segment_Bottom		Bone Index: 3
Bone Name: Tail_Segment_Middle		Bone Index: 4
Bone Name: Tail_Segment_Top			Bone Index: 5
Bone Name: Tail_Segment_Tip			Bone Index: 6
Bone Name: Spine_Bottom				Bone Index: 7
Bone Name: Spine_Middle				Bone Index: 8
Bone Name: Spine_Top				Bone Index: 9
Bone Name: Neck_Bottom				Bone Index: 10
Bone Name: Neck_Top					Bone Index: 11
Bone Name: Head						Bone Index: 12
Bone Name: Hat						Bone Index: 13
Bone Name: Head_Extra				Bone Index: 14
Bone Name: Jaw_Top					Bone Index: 15
Bone Name: Jaw_Top_Tipe				Bone Index: 16
Bone Name: Nose_Bottom				Bone Index: 17
Bone Name: Nose_Top					Bone Index: 18
Bone Name: Tooth_Top				Bone Index: 19
Bone Name: Jaw_Bottom				Bone Index: 20
Bone Name: Eyes.L					Bone Index: 21
Bone Name: Jaw_Support.L			Bone Index: 22
Bone Name: Jaw_Support.R			Bone Index: 23
Bone Name: Eyes.R					Bone Index: 24
Bone Name: Shoulder.L				Bone Index: 25
Bone Name: Arm.L					Bone Index: 26
Bone Name: Forearm.L				Bone Index: 27
Bone Name: Wrist.L					Bone Index: 28
Bone Name: Hand.L					Bone Index: 29
Bone Name: Finger_Pinky_Palm.L		Bone Index: 30
Bone Name: Finger_Pinky_Bottom.L	Bone Index: 31
Bone Name: Finger_Pinky_Middle.L	Bone Index: 32
Bone Name: Finger_Pinky_Top.L		Bone Index: 33
Bone Name: Finger_Ring_Palm.L		Bone Index: 34
Bone Name: Finger_Ring_Bottom.L		Bone Index: 35
Bone Name: Finger_Ring_Middle.L		Bone Index: 36
Bone Name: Finger_Ring_Top.L		Bone Index: 37
Bone Name: Finger_Middle_Palm.L		Bone Index: 38
Bone Name: Finger_Middle_Bottom.L	Bone Index: 39
Bone Name: Finger_Middle_Middle.L	Bone Index: 40
Bone Name: Finger_Middle_Top.L		Bone Index: 41
Bone Name: Finger_Index_Palm.L		Bone Index: 42
Bone Name: Finger_Index_Bottom.L	Bone Index: 43
Bone Name: Finger_Index_Middle.L	Bone Index: 44
Bone Name: Finger_Index_Top.L		Bone Index: 45
Bone Name: Finger_Thumb_Bottom.L	Bone Index: 46
Bone Name: Finger_Thumb_Middle.L	Bone Index: 47
Bone Name: Finger_Thumb_Top.L		Bone Index: 48
Bone Name: Tool.L					Bone Index: 49
Bone Name: Shoulder.R				Bone Index: 50
Bone Name: Arm.R					Bone Index: 51
Bone Name: Forearm.R				Bone Index: 52
Bone Name: Wrist.R					Bone Index: 53
Bone Name: Hand.R					Bone Index: 54
Bone Name: Finger_Pinky_Palm.R		Bone Index: 55
Bone Name: Finger_Pinky_Bottom.R	Bone Index: 56
Bone Name: Finger_Pinky_Middle.R	Bone Index: 57
Bone Name: Finger_Pinky_Top.R		Bone Index: 58
Bone Name: Finger_Ring_Palm.R		Bone Index: 59
Bone Name: Finger_Ring_Bottom.R		Bone Index: 60
Bone Name: Finger_Ring_Middle.R		Bone Index: 61
Bone Name: Finger_Ring_Top.R		Bone Index: 62
Bone Name: Finger_Middle_Palm.R		Bone Index: 63
Bone Name: Finger_Middle_Bottom.R	Bone Index: 64
Bone Name: Finger_Middle_Middle.R	Bone Index: 65
Bone Name: Finger_Middle_Top.R		Bone Index: 66
Bone Name: Finger_Index_Palm.R		Bone Index: 67
Bone Name: Finger_Index_Bottom.R	Bone Index: 68
Bone Name: Finger_Index_Middle.R	Bone Index: 69
Bone Name: Finger_Index_Top.R		Bone Index: 70
Bone Name: Finger_Thumb_Bottom.R	Bone Index: 71
Bone Name: Finger_Thumb_Middle.R	Bone Index: 72
Bone Name: Finger_Thumb_Top.R		Bone Index: 73
Bone Name: Tool.R					Bone Index: 74
Bone Name: Bag						Bone Index: 75
Bone Name: Belly					Bone Index: 76
Bone Name: Hip.L					Bone Index: 77
Bone Name: Thigh.L					Bone Index: 78
Bone Name: Shin.L					Bone Index: 79
Bone Name: Ankle.L					Bone Index: 80
Bone Name: Hip.R					Bone Index: 81
Bone Name: Thigh.R					Bone Index: 82
Bone Name: Shin.R					Bone Index: 83
Bone Name: Ankle.R					Bone Index: 84
Bone Name: FootIK_Controller.L		Bone Index: 85
Bone Name: HeelIK.L					Bone Index: 86
Bone Name: Foot.L					Bone Index: 87
Bone Name: Toes.L					Bone Index: 88
Bone Name: FootIK_Controller.R		Bone Index: 89
Bone Name: HeelIK.R					Bone Index: 90
Bone Name: Foot.R					Bone Index: 91
Bone Name: Toes.R					Bone Index: 92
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
			Grapple_Start,			// 6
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
			Grappling,				// 40
			Spade_Holding,			// 41
			Spade_Hit,				// 42
			LENGTH
		};
		static std::string ToString(Enum e) {
			switch (e)
			{
			case Animation::Enum::T_Pose: return "T_Pose";
			case Animation::Enum::Idle: return "Idle";
			case Animation::Enum::Running: return "Running";
			case Animation::Enum::Walking: return "Walking";
			case Animation::Enum::Jumping: return "Jumping";
			case Animation::Enum::Damage: return "Damage";
			case Animation::Enum::Grapple_Start: return "Grapple_Start";
			case Animation::Enum::Hanging: return "Hanging";
			case Animation::Enum::Falling: return "Falling";
			case Animation::Enum::Pickaxe_Mining: return "Pickaxe_Mining";
			case Animation::Enum::Spade_Mining: return "Spade_Mining";
			case Animation::Enum::Bomb_Throwing: return "Bomb_Throwing";
			case Animation::Enum::Firework_Throwing: return "Firework_Throwing";
			case Animation::Enum::Mushroom_Eating: return "Mushroom_Eating";
			case Animation::Enum::Weapon_Switch_L: return "Weapon_Switch_L";
			case Animation::Enum::Weapon_Switch_R: return "Weapon_Switch_R";
			case Animation::Enum::Respawn: return "Respawn";
			case Animation::Enum::Pickaxe_Bedrock: return "Pickaxe_Bedrock";
			case Animation::Enum::Spade_Bedrock: return "Spade_Bedrock";
			case Animation::Enum::Emote_Nose_Scratch: return "Emote_Nose_Scratch";
			case Animation::Enum::Emote_Wave: return "Emote_Wave";
			case Animation::Enum::Emote_Suprised: return "Emote_Suprised";
			case Animation::Enum::Emote_Sinister: return "Emote_Sinister";
			case Animation::Enum::Death: return "Death";
			case Animation::Enum::Emote_Search: return "Emote_Search";
			case Animation::Enum::Emote_Cute: return "Emote_Cute";
			case Animation::Enum::Emote_Dance: return "Emote_Dance";
			case Animation::Enum::Emote_Laugh: return "Emote_Laugh";
			case Animation::Enum::Pickaxe_Lobby: return "Pickaxe_Lobby";
			case Animation::Enum::Spade_Lobby: return "Spade_Lobby";
			case Animation::Enum::Grapple_Lobby: return "Grapple_Lobby";
			case Animation::Enum::Bomb_Lobby: return "Bomb_Lobby";
			case Animation::Enum::Firework_Lobby: return "Firework_Lobby";
			case Animation::Enum::Jump_Start: return "Jump_Start";
			case Animation::Enum::Jump_Middle: return "Jump_Middle";
			case Animation::Enum::Jump_End: return "Jump_End";
			case Animation::Enum::Weapon_Switch_Both: return "Weapon_Switch_Both";
			case Animation::Enum::Bomb_Reload: return "Bomb_Reload";
			case Animation::Enum::Pickaxe_Holding: return "Pickaxe_Holding";
			case Animation::Enum::Bomb_Holding: return "Bomb_Holding";
			case Animation::Enum::Grappling: return "Grappling";
			case Animation::Enum::Spade_Holding: return "Spade_Holding";
			case Animation::Enum::Spade_Hit: return "Spade_Hit";
			case Animation::Enum::LENGTH: return "LENGTH";
			default: return "";
			}
		}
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
			OnSpadeHit,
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
			OnGrappleStart,			// grappling hook is active
			OnGrappleHanging,			// grappling hook reached target
			OnGrappling,			// still grappling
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
		static std::string ToString(Enum e) {
			switch (e)
			{
			case EventId::Enum::NoMovement: return "NoMovement";
			case EventId::Enum::MediumMovement: return "MediumMovement";
			case EventId::Enum::FullMovement: return "FullMovement";
			case EventId::Enum::OnDeath: return "OnDeath";
			case EventId::Enum::OnRespawn: return "OnRespawn";
			case EventId::Enum::OnDamage: return "OnDamage";
			case EventId::Enum::OnJumping: return "OnJumping";
			case EventId::Enum::OnFalling: return "OnFalling";
			case EventId::Enum::OnLanding: return "OnLanding";
			case EventId::Enum::OnMushroomEating: return "OnMushroomEating";
			case EventId::Enum::Finished: return "Finished";
			case EventId::Enum::OnWeaponSwitchL: return "OnWeaponSwitchL";
			case EventId::Enum::OnWeaponSwitchR: return "OnWeaponSwitchR";
			case EventId::Enum::OnWeaponSwitchBoth: return "OnWeaponSwitchBoth";
			case EventId::Enum::OnPickaxeMining: return "OnPickaxeMining";
			case EventId::Enum::OnPickaxeBedrock: return "OnPickaxeBedrock";
			case EventId::Enum::OnLobbyPickaxe: return "OnLobbyPickaxe";
			case EventId::Enum::OnSpadeMining: return "OnSpadeMining";
			case EventId::Enum::OnSpadeHit: return "OnSpadeHit";
			case EventId::Enum::OnSpadeBedrock: return "OnSpadeBedrock";
			case EventId::Enum::OnLobbySpade: return "OnLobbySpade";
			case EventId::Enum::OnBombThrowing: return "OnBombThrowing";
			case EventId::Enum::OnBombReload: return "OnBombReload";
			case EventId::Enum::OnLobbyBomb: return "OnLobbyBomb";
			case EventId::Enum::OnFireworkThrowing: return "OnFireworkThrowing";
			case EventId::Enum::OnLobbyFirework: return "OnLobbyFirework";
			case EventId::Enum::OnJetpack: return "OnJetpack";
			case EventId::Enum::OnJetpackRelease: return "OnJetpackRelease";
			case EventId::Enum::OnLobbyJetpack: return "OnLobbyJetpack";
			case EventId::Enum::OnGrappleStart: return "OnGrappleStart";
			case EventId::Enum::OnGrappleHanging: return "OnGrappleHanging";
			case EventId::Enum::OnGrappling: return "OnGrappling";
			case EventId::Enum::OnGrappleRelease: return "OnGrappleRelease";
			case EventId::Enum::OnLobbyGrapple: return "OnLobbyGrapple";
			case EventId::Enum::OnEmote0: return "OnEmote0";
			case EventId::Enum::OnEmote1: return "OnEmote1";
			case EventId::Enum::OnEmote2: return "OnEmote2";
			case EventId::Enum::OnEmote3: return "OnEmote3";
			case EventId::Enum::OnEmote4: return "OnEmote4";
			case EventId::Enum::OnEmote5: return "OnEmote5";
			case EventId::Enum::OnEmote6: return "OnEmote6";
			case EventId::Enum::OnEmote7: return "OnEmote7";
			case EventId::Enum::OnEmote8: return "OnEmote8";
			case EventId::Enum::OnEmote9: return "OnEmote9";
			case EventId::Enum::LENGTH: return "LENGTH";
			default: return "";
			}
		}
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
			SpadeHolding,
			LobbySpade,
			SpadeHit,
			//Bomb
			BombHolding,
			BombReloading,
			BombThrowing,
			LobbyBomb,
			//Firework
			Firework,
			LobbyFirework,
			//Jetpack
			Jetpack,
			LobbyJetpack,
			//Grapple
			GrappleStart,
			Grappling,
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
		static std::string ToString(Enum e) {
			switch (e)
			{
			case ModeId::Enum::Error: return "Error";
			case ModeId::Enum::Idle: return "Idle";
			case ModeId::Enum::Run: return "Run";
			case ModeId::Enum::Walk: return "Walk";
			case ModeId::Enum::Damaged: return "Damaged";
			case ModeId::Enum::Fall: return "Fall";
			case ModeId::Enum::Land: return "Land";
			case ModeId::Enum::JumpStart: return "JumpStart";
			case ModeId::Enum::JumpMiddle: return "JumpMiddle";
			case ModeId::Enum::JumpEnd: return "JumpEnd";
			case ModeId::Enum::Death: return "Death";
			case ModeId::Enum::Respawn: return "Respawn";
			case ModeId::Enum::Eating: return "Eating";
			case ModeId::Enum::SwitchL: return "SwitchL";
			case ModeId::Enum::SwitchR: return "SwitchR";
			case ModeId::Enum::SwitchBoth: return "SwitchBoth";
			case ModeId::Enum::PickaxeMining: return "PickaxeMining";
			case ModeId::Enum::PickaxeMiningBedrock: return "PickaxeMiningBedrock";
			case ModeId::Enum::PickaxeHolding: return "PickaxeHolding";
			case ModeId::Enum::LobbyPickaxe: return "LobbyPickaxe";
			case ModeId::Enum::Spade: return "Spade";
			case ModeId::Enum::SpadeBedrock: return "SpadeBedrock";
			case ModeId::Enum::LobbySpade: return "LobbySpade";
			case ModeId::Enum::SpadeHit: return "SpadeHit";
			case ModeId::Enum::SpadeHolding: return "SpadeHolding";
			case ModeId::Enum::BombHolding: return "BombHolding";
			case ModeId::Enum::BombReloading: return "BombRealoding";
			case ModeId::Enum::BombThrowing: return "BombThrowing";
			case ModeId::Enum::LobbyBomb: return "LobbyBomb";
			case ModeId::Enum::Firework: return "Firework";
			case ModeId::Enum::LobbyFirework: return "LobbyFirework";
			case ModeId::Enum::Jetpack: return "Jetpack";
			case ModeId::Enum::LobbyJetpack: return "LobbyJetpack";
			case ModeId::Enum::GrappleStart: return "GrappleStart";
			case ModeId::Enum::Grappling: return "Grappling";
			case ModeId::Enum::GrappleHanging: return "GrappleHanging";
			case ModeId::Enum::LobbyGrapple: return "LobbyGrapple";
			case ModeId::Enum::Emote0: return "Emote0";
			case ModeId::Enum::Emote1: return "Emote1";
			case ModeId::Enum::Emote2: return "Emote2";
			case ModeId::Enum::Emote3: return "Emote3";
			case ModeId::Enum::Emote4: return "Emote4";
			case ModeId::Enum::Emote5: return "Emote5";
			case ModeId::Enum::Emote6: return "Emote6";
			case ModeId::Enum::Emote7: return "Emote7";
			case ModeId::Enum::Emote8: return "Emote8";
			case ModeId::Enum::Emote9: return "Emote9";
			case ModeId::Enum::LENGTH: return "LENGTH";
			default: return "";
			}
		}
	}

	struct AnimationData {
		PlayerStateMachine::Animation::Enum m_animationType;
		float m_animationSpeed = 1.f;
	};

	class AnimationStateMachine : public StateMachine<AnimationData>
	{
	private:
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
			modesData[ModeId::Spade] = AnimationData(PlayerStateMachine::Animation::Spade_Mining, 1.f);				
			modesData[ModeId::SpadeBedrock] = AnimationData(PlayerStateMachine::Animation::Spade_Bedrock, 1.f);		
			modesData[ModeId::LobbySpade] = AnimationData(PlayerStateMachine::Animation::Spade_Lobby, 1.f);			// doesn't exist yet
			modesData[ModeId::SpadeHolding] = AnimationData(PlayerStateMachine::Animation::Spade_Holding, 1.f);
			modesData[ModeId::SpadeHit] = AnimationData(PlayerStateMachine::Animation::Spade_Hit, 1.f);
			//Bomb
			modesData[ModeId::BombThrowing] = AnimationData(PlayerStateMachine::Animation::Bomb_Throwing, 1.f);
			modesData[ModeId::BombHolding] = AnimationData(PlayerStateMachine::Animation::Bomb_Holding, 1.f);
			modesData[ModeId::BombReloading] = AnimationData(PlayerStateMachine::Animation::Bomb_Reload, 1.f);
			modesData[ModeId::LobbyBomb] = AnimationData(PlayerStateMachine::Animation::Bomb_Lobby, 1.f);			// doesn't exist yet
			//Firework
			modesData[ModeId::Firework] = AnimationData(PlayerStateMachine::Animation::Firework_Throwing, 1.f);		// doesn't exist yet
			modesData[ModeId::LobbyFirework] = AnimationData(PlayerStateMachine::Animation::Firework_Lobby, 1.f);	// doesn't exist yet
			//Jetpack
			modesData[ModeId::Jetpack] = AnimationData(PlayerStateMachine::Animation::T_Pose, 1.f);					// doesn't exist yet
			modesData[ModeId::LobbyJetpack] = AnimationData(PlayerStateMachine::Animation::T_Pose, 1.f);			// doesn't exist yet
			//Grapple
			modesData[ModeId::GrappleStart] = AnimationData(PlayerStateMachine::Animation::Grapple_Start, 1.f);
			modesData[ModeId::Grappling] = AnimationData(PlayerStateMachine::Animation::Grappling, 1.f);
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
			StateMachine::addTransition(ModeId::Walk, ModeId::Idle, EventId::NoMovement);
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
			StateMachine::addTransition(ModeId::Land, ModeId::Idle, EventId::Finished);
			// Death
			StateMachine::addTransition(group_all, ModeId::Death, EventId::OnDeath);
			StateMachine::addTransition(ModeId::Death, ModeId::Respawn, EventId::OnRespawn);
			StateMachine::addTransition(ModeId::Respawn, ModeId::Idle, EventId::Finished);
			// Take Damage
			StateMachine::addTransition(group_all - ModeId::Death, ModeId::Damaged, EventId::OnDamage);
			StateMachine::addTransition(ModeId::Damaged, ModeId::Idle, EventId::Finished);
			// Grapple
			StateMachine::addTransition(group_all - ModeId::Death - ModeId::Damaged - ModeId::GrappleStart - ModeId::Grappling - ModeId::GrappleHanging, ModeId::GrappleStart, EventId::OnGrappleStart);
			StateMachine::addTransition(ModeId::GrappleStart, ModeId::Grappling, EventId::Finished);
			StateMachine::addTransition(ModeId::Grappling, ModeId::GrappleHanging, EventId::Finished);
			StateMachine::addTransition(ModeId::GrappleHanging, ModeId::GrappleHanging, EventId::OnGrappleHanging); // Grapple hanging Looping
			StateMachine::addTransition(ModeId::GrappleStart, ModeId::Fall, EventId::OnGrappleRelease);
			StateMachine::addTransition(ModeId::Grappling, ModeId::Fall, EventId::OnGrappleRelease);
			StateMachine::addTransition(ModeId::GrappleHanging, ModeId::Fall, EventId::OnGrappleRelease);

			// Bomb (Applied to right arm)
			//StateMachine::addTransition(group_all - ModeId::Death - ModeId::BombThrowing, ModeId::BombThrowing, EventId::OnBombThrowing);
			//StateMachine::addTransition(ModeId::BombThrowing, ModeId::BombReloading, EventId::OnBombReload);
			//StateMachine::addTransition(ModeId::BombReloading, ModeId::BombHolding, EventId::Finished);
			//StateMachine::addTransition(ModeId::BombHolding, ModeId::BombHolding, EventId::Finished);		//Loop still holding bomb
			// Pickaxe (Applied to right arm)
			//StateMachine::addTransition(group_all - ModeId::Death - ModeId::PickaxeMining - ModeId::PickaxeMiningBedrock, ModeId::PickaxeMining, EventId::OnPickaxeMining);
			//StateMachine::addTransition(group_all - ModeId::Death - ModeId::PickaxeMining - ModeId::PickaxeMiningBedrock, ModeId::PickaxeMiningBedrock, EventId::OnPickaxeMining);
			//StateMachine::addTransition(ModeId::PickaxeMining, ModeId::PickaxeHolding, EventId::Finished);
			//StateMachine::addTransition(ModeId::PickaxeMiningBedrock, ModeId::PickaxeHolding, EventId::Finished);
			//StateMachine::addTransition(ModeId::PickaxeHolding, ModeId::PickaxeHolding, EventId::Finished);		//Loop still holding pickaxe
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

	protected:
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
			// Force idle as start mode
			StateMachine::setMode(ModeId::Idle);
		}
	};
}
