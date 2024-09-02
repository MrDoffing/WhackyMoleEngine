#pragma once
#include "GameObject.h"
#include "NetworkUtility.h"
#include "PlayerStateMessages.h"
#include "I_Player.h"
#include "EnemyPlayer.h"

/*
* The purpose of this class is to relay information between the client players. (Client -> Remote)
* Is a network synced object so it will receive and send message between clients.
* PlayerClient and EnemyPlayer will each have their own reference to a PlayerData object.
* There will exist one PlayerData object for each player. Will contains all player relevant data.
*/
class PlayerState : public GameObject, public I_Player
{
public: /* STRUCTS */
	struct PlayerData {
		ClientID clientId = CLIENT_ID_NULL;
		std::string name;
		float3 teamColor;
		float maxHealth = 0;
		float health = 0;
		int scoreBag = 0;
		int scoreBank = 0;
	};
	struct UpdateEnemyData {
		float3 position;
		DirectX::SimpleMath::Quaternion rotation;
		float3 direction;
		NetShared::AnimationEvent animation;
		GrappleData grappleData;
	};

private: /* VARIABLES */
	// Player Info
	PlayerData m_data;
	GameObject* m_playerObject = nullptr; // points at host player (PlayerClient, Bot) 
	std::shared_ptr<EnemyPlayer> m_enemyObject; // points at client player (EnemyPlayer)

private: /* FUNCTION */
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void setupEnemy(const PlayerData& data);

	// Returns true if not host. Used to return early in host designated functions.
	bool assertHost() const;

public: /* FUNCTION */
	const PlayerData& getData() const { return m_data; }

	void initialize(const PlayerData& data, GameObject* playerPtr);
	void updateEnemy(const UpdateEnemyData& data);

	/* Message Function */

	void jetpackThruster(bool active);
	void jetpackDash(float3 direction);

	/* IPlayer Interface */
	GameObject* getGameObject() const override;
	ClientID getClientId() const override;
	float getMaxHealth() const override;
	float getHealth() const override;
	int getBagScore() const override;
	void giveBagScore(int score) override;
	int getBankScore() const override;
	void giveBankScore(int score);
	bool isAlive() const override;
	void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) override;
	/* ----------------- */

	PlayerState();
};

inline DataStream& operator>>(DataStream& packet, PlayerState::PlayerData& data)
{
	packet >> data.clientId >> data.name >> data.teamColor >> data.maxHealth >> data.health >> data.scoreBag >> data.scoreBank;
	return packet;
}
inline DataStream& operator<<(DataStream& packet, const PlayerState::PlayerData& data)
{
	packet << data.clientId << data.name << data.teamColor << data.maxHealth << data.health << data.scoreBag << data.scoreBank;
	return packet;
}

inline DataStream& operator>>(DataStream& packet, PlayerState::UpdateEnemyData& data)
{
	packet >> data.position >> data.rotation >> data.direction >> data.animation >> data.grappleData;
	return packet;
}
inline DataStream& operator<<(DataStream& packet, const PlayerState::UpdateEnemyData& data)
{
	packet << data.position << data.rotation << data.direction << data.animation << data.grappleData;
	return packet;
}