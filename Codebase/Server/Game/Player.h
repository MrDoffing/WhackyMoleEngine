#pragma once
#include <SFML/Network.hpp>
#include <iostream>
#include "NetworkUtility.h"
#include "GameClientConnection.h"

class Player
{
private:
	std::shared_ptr<GameClientConnection> m_client;

	//General variables
	bool m_ready; //Used for ready check in lobby before game start.
	bool m_loaded = false; //Used to know if this player has loaded the map before game start
	float m_maxHealth = 100.0f;
	float m_health = 100.0f;
	bool m_dead = false;
	int m_scoreInventory = 0;
	int m_scoreBank = 0;
	int m_kills = 0;
	int m_deaths = 0;

	std::chrono::time_point<std::chrono::steady_clock> m_sendTime;
	double m_ping = 0.0;
	bool m_waitingForPingResponse = false;

	float3 m_pos;
	float3 m_dir;
	DirectX::SimpleMath::Quaternion m_rot;

	bool m_digging = false;
	GrappleData m_grapplingData;

	float3 m_color = float3(1.f, 1.f, 1.f);

	std::string m_previousName = ""; // used to check if name has been updated
	bool m_resyncReadyData = false;

public:
	std::shared_ptr<GameClientConnection> getClient() const;

	std::shared_ptr<std::vector<NetShared::PlayerBomb>> m_bombs;
	std::vector<NetShared::MineralDropData> m_mineralShards;
	void handleMineralShards(std::vector<NetShared::MineralDropData>);
	bool claimMineralShard(UINT64 shardId);

	NetShared::AnimationEvent m_currentAnimation;

	//Constructor
	Player(std::shared_ptr<GameClientConnection> client);
	//Destructor
	~Player();

	//Returns true if player died
	bool takeDamage(float dmg);
	void addScoreToInventory(int score);
	void addScoreToBank(int amount);
	void addScoreToKill(int amount);
	void addScoreToDeath(int amount);

	void clear();

	//Health functions
	void clampHealth();
	void respawn();

	//Get-Set functions
	void setReadyStatus(bool status);
	void setLoaded(bool status);
	void setPos(float3 pos);
	void setRot(DirectX::SimpleMath::Quaternion rot);
	void setColor(float3 color);
	void setPing(double ping);
	void setDig(bool state);
	void startGrapple(bool state, float3 pos, float3 dir);
	void stopGrapple(bool state);
	void setPingSendTime(std::chrono::time_point<std::chrono::steady_clock> sendTime);

	bool getReadyStatus() const;
	bool getLoaded() const;
	float3 getPos() const;
	DirectX::SimpleMath::Quaternion getRot() const;
	float3 getDir() const;
	float3 getColor() const;
	double getPing() const;
	bool getDig();
	GrappleData getGrappleData() const;
	// Returns true if readySet data needs to be resynced. 
	bool queryResyncReadySetData();
	const ServerToClient::ReadySet& getReadySetData() const;

	float getHealth() const;
	int getScoreInInventory() const;
	int getScoreInBank() const;
	int getScoreTotal() const;

	ServerToClient::ScoreBoardEntry getScoreboardStats() const;

	std::chrono::time_point<std::chrono::steady_clock> getPingSendTime() const;

	std::shared_ptr<std::vector<NetShared::PlayerBomb>> getBombs() const;
	void cleanBombs();
	void handleBombs(std::vector<NetShared::PlayerBomb> bd);
};
