#pragma once

enum class PlayerStateMessage {
	/* PlayerState */
	// Setup
	Initialize,
	GiveBagScore,
	SetBagScore,
	SetBankScore,
	SetHealth,
	SetKills,
	Request_GiveBagScore,
	Request_GiveBankScore,
	Request_DealDamage,
	Request_EarnKill,

	// Player Events
	OnHealthChanged,
	OnBagChanged,
	OnBankChanged,
	OnDeath,
	OnRespawn,
	OnRegenerate,
	OnKnockback,

	/* EnemyPlayer */ 
	// Note: Are forwarded to EnemyPlayer class in onPlayerStateMessage()
	// General
	UpdateEnemy,
	// Jetpack
	JetpackThruster,
	JetpackDash,
	// Deposit
	Deposit,
	AddKillfeed,
};

struct UpdateEnemyData {
	float3 position;
	DirectX::SimpleMath::Quaternion rotation;
	float3 direction;
	NetShared::AnimationEvent animation;
	GrappleData grappleData;
	NetShared::ActiveWeaponTool activeTool;
};


inline DataStream& operator>>(DataStream& packet, UpdateEnemyData& data)
{
	packet >> data.position >> data.rotation >> data.direction >> data.animation >> data.grappleData >> data.activeTool;
	return packet;
}
inline DataStream& operator<<(DataStream& packet, const UpdateEnemyData& data)
{
	packet << data.position << data.rotation << data.direction << data.animation << data.grappleData << data.activeTool;
	return packet;
}