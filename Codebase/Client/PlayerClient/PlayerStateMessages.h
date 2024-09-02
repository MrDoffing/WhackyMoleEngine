#pragma once

enum class PlayerStateMessage {
	/* PlayerState */
	// Setup
	Initialize,
	GiveBagScore,
	Update_BagScore,
	Update_BankScore,
	Update_Health,
	Request_giveBagScore,
	Request_giveBankScore,
	Request_DealDamage,
	//GiveBankScore,
	/* EnemyPlayer */ 
	// Note: Are forwarded to EnemyPlayer class in onPlayerStateMessage()
	// General
	UpdateEnemy,
	// Jetpack
	JetpackThruster,
	JetpackDash
};

struct UpdateEnemyData {
	float3 position;
	DirectX::SimpleMath::Quaternion rotation;
	float3 direction;
	NetShared::AnimationEvent animation;
	GrappleData grappleData;
};

inline DataStream& operator>>(DataStream& packet, UpdateEnemyData& data)
{
	packet >> data.position >> data.rotation >> data.direction >> data.animation >> data.grappleData;
	return packet;
}
inline DataStream& operator<<(DataStream& packet, const UpdateEnemyData& data)
{
	packet << data.position << data.rotation << data.direction << data.animation << data.grappleData;
	return packet;
}