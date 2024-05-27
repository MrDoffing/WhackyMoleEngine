#pragma once
#include "GameObject.h"
#include "NetworkUtility.h"
#include "EnemyPlayer.h"
#include "PlayerStateMessages.h"

/*
* The purpose of this class is to relay information between the client players. (Client -> Remote)
* Is a network synced object so it will receive and send message between clients.
* PlayerClient and EnemyPlayer will each have their own reference to a PlayerData object.
* There will exist one PlayerData object for each player. Will contains all player relevant data.
*/
class PlayerState : public GameObject
{
private: /* VARIABLES */
	// Player Info
	ClientID m_clientId = CLIENT_ID_NULL;
	GameObject* m_playerObject = nullptr; // points at host player (PlayerClient, Bot) 
	EnemyPlayer* m_enemyObject = nullptr; // points at client player (EnemyPlayer)

private: /* FUNCTION */
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void onInternalMessage(int type, DataStream& message) override;
	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	void linkToEnemy();

	// Returns true if not host. Used to return early in host designated functions.
	bool assertHost() const;

public: /* FUNCTION */
	ClientID getClientId() const;

	void initialize(ClientID clientId, GameObject* playerPtr);

	/* Message Function */

	void jetpackThruster(bool active);
	void jetpackDash(float3 direction);

	PlayerState();
};