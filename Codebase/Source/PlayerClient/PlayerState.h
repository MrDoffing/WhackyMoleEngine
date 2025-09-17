#pragma once
#include "GameObject.h"
#include "PlayerObject.h"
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
class PlayerState : public GameObject, public I_Player, private I_PlayerEvents
{
public: /* STRUCTS */
	struct PlayerData {
		ClientID clientId = CLIENT_ID_NULL;
		CSteamID steamId = k_steamIDNil;
		std::wstring name;
		int teamIndex = -1;
		float3 teamColor;
		float maxHealth = 0;
		float health = 0;
		int scoreBag = 0;
		int scoreBank = 0;
		int nrOfkills = 0;
		int nrOfDeaths = 0;
		PlayerLoadoutInfo loadoutInfo{};
	};

private: /* VARIABLES */
	// Player Info
	bool m_isInitialized = false;
	PlayerData m_data;
	PlayerObject* m_playerObject = nullptr; // points at player object (PlayerClient, Bot, EnemyPlayer) 

	//Health regen
	float m_regenTimer = 0.0;
	const float m_regenTimerThreshold = 8.0;
	const float m_regenRate = 100.f / 3.f;

	// Respawning
	float m_respawnTimer = 0;
	const float m_respawnTime = 5.0f; // seconds

private: /* FUNCTION */
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void markForDeletion() override;

	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void setupEnemy(const PlayerData& data);

	// Returns true if not host. Used to return early in host designated functions.
	bool assertHost() const;

	// Data Setters
	void setHealth(float health);
	void setBag(int score);
	void setBank(int score);
	void setKills(int kills);

	// Health Regeneration Methods
	void regenerateHealth(float dt);
	void resetRegen();

	// Respawn Logic
	void handleRespawning(float dt);

	/* I_PlayerEvents Interace */ // Forwards calls to playerObject and sync to other clients
	void onHealthChanged(float previousHealth) override;
	void onBagChanged(int previousBag) override;
	void onBankChanged(int previousBank) override;
	void onDeath() override;
	void onRespawn(float3 position) override;
	void onRegenerate(bool isStarting) override;
	void onKnockback(float3 knockback) override;
	void onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message) override {}

public: /* FUNCTION */
	const PlayerData& getData() const { return m_data; }
	const ServerToClient::ScoreBoardEntry getScoreBoardEntry() const;

	void initialize(const PlayerData& data, PlayerObject* playerPtr);
	bool isInitialized() const;

	/* Message Function */

	void updateEnemy(const UpdateEnemyData& data);
	void syncAnimation(UINT64 animationEventId);
	void syncDigAnimation();
	void syncJetpackThruster(bool active);
	void syncJetpackDash(float3 direction);
	void syncDepositEffect(bool enabled, float3 target);

	/* IPlayer Interface */
	PlayerObject* getPlayerObject() const override;
	ClientID getClientId() const override;
	float getMaxHealth() const override;
	float getHealth() const override;
	int getBagScore() const override;
	void giveBagScore(int score) override;
	int getBankScore() const override;
	void giveBankScore(int score) override;
	bool isAlive() const override;
	void earnKill() override;
	void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) override;
	/* ----------------- */

	void imgui_cheatSheet();

	PlayerState();
};

inline DataStream& operator>>(DataStream& packet, PlayerState::PlayerData& data)
{
	uint64 steamId;
	packet >> data.clientId >> steamId >> data.name >> data.teamIndex >> data.teamColor >> data.maxHealth >> data.health >> data.scoreBag >> data.scoreBank >> data.loadoutInfo;
	data.steamId = CSteamID(steamId);
	return packet;
}
inline DataStream& operator<<(DataStream& packet, const PlayerState::PlayerData& data)
{
	packet << data.clientId << data.steamId.ConvertToUint64() << data.name << data.teamIndex << data.teamColor << data.maxHealth << data.health << data.scoreBag << data.scoreBank << data.loadoutInfo;
	return packet;
}