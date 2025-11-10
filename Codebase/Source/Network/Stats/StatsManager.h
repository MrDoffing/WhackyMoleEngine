#pragma once
#include "IOSteamStats.h"

class StatsManager {
public:
	/* List of achievements.
	* Note: Some achievements are linked to a stat and is achieved automatically.
	*		They shall not be earned through StatsManager::earnAchievement!
	*/
	enum class Achievement {
		start_game,
		kills_1000, // linked to stat 'kills'
		first_mineral, // linked to stat 'minerals'
		completed_tutorial,
		LENGTH
	};
	/* List of User Stats */
	enum class UserStat {
		kills,
		minerals,
		LENGTH
	};

private:
	IOSteamStats m_ioStats;
	bool m_updatedUserStats = false;
	float m_storeStatsTimer = 0;
	const float m_storeStatsCycleDuration = 1.f; // in seconds

	bool m_earnedStartGameAchievement = false;

private:
	std::string getApiName(Achievement achievement) const;
	std::string getApiName(UserStat stat) const;

public:

	// Request stats for user. Has to be called once during init.
	void requestCurrentStats();
	// Needs to be true before calling any stat changing method.
	bool isInterfaceAvailable() const;

	void earnAchievement(Achievement achievement);
	void userStat_earnKill();
	void userStat_collectedMinerals(int count);

	void update(float dt);
	
	void imguiProperties();

	StatsManager();
};