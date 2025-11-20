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
		kills_1000,
		minerals_collected_5000,
		completed_tutorial,
		unlock_shovel,
		unlock_drill,
		unlock_rocket,
		unlock_magnetic_bomb,
		unlock_detonable_bomb,
		unlock_jetpack,
		suicide, // unlocks hat dunce
		LENGTH
	};

	/* List of User Stats */
	enum class UserStat {
		kills,
		deaths,
		minerals_collected,
		minerals_deposited,
		terrain_destroyed_melee,
		terrain_destroyed_bomb,
		matches_won,
		matches_lost,
		minerals_stolen_magnet,
		minerals_destroyed_bombs,
		long_range_kills,
		LENGTH
	};


private:
	struct AchievementInfo {
		std::string apiName;
		bool linkedToUserData = false;
		UserStat userStat;
		float userStatMaxValue = 0;
		AchievementInfo(std::string _apiName = "") : apiName(_apiName) {}
		AchievementInfo(std::string _apiName, UserStat _userStat, float _userStatMaxValue) :
			apiName(_apiName), 
			linkedToUserData(true), 
			userStat(_userStat),
			userStatMaxValue(_userStatMaxValue) { }
	};
	std::array<AchievementInfo, (int)Achievement::LENGTH> m_achievementsInfo;

	enum class UserStatDataType {
		Int,
		Float
	};
	struct UserStatInfo {
		std::string apiName;
		UserStatDataType dataType = UserStatDataType::Int;
	};
	std::array<UserStatInfo, (int)UserStat::LENGTH> m_userStatsInfo;

private:
	IOSteamStats m_ioStats;

	const bool AUTO_UPLOAD_STATS = false; // Note: steam api recommends not to repeatedly upload stats. Prefer to upload manually.
	bool m_updatedUserStats = false;
	float m_storeStatsTimer = 0;
	const float m_storeStatsCycleDuration = 1.f; // in seconds

	bool m_earnedStartGameAchievement = false;

private:
	std::string getApiName(Achievement achievement) const;
	std::string getApiName(UserStat stat) const;
	const AchievementInfo& getAchievementInfo(Achievement achievement) const;
	const UserStatInfo& getUserStatInfo(UserStat stat) const;

	bool getUserStat(UserStat stat, float& value) const;

	void incrementStat(UserStat stat, int amount);
	void incrementStat(UserStat stat, float amount);

public:

	// Request stats for user. Has to be called once during init.
	void requestCurrentStats();
	// Upload stats to steam. User will get notified if any achievement are completed.
	void uploadStats();
	// Needs to be true before calling any stat changing method.
	bool isInterfaceAvailable() const;

	bool getAchievement(Achievement achievement) const;
	/* Returns achievement progress (between 0 and 1) if linked to user stat. */
	float getAchievementProgress(Achievement achievement) const;

	void earnAchievement(Achievement achievement);
	void userStat_incrementKills(int kills);
	void userStat_incrementDeaths(int deaths);
	void userStat_incrementMineralsCollected(int count);
	void userStat_incrementMineralsDeposited(int count);
	void userStat_incrementTerrainDestroyedMelee(float amount);
	void userStat_incrementTerrainDestroyedBomb(float amount);
	void userStat_wonMatch();
	void userStat_lostMatch();
	void userStat_incrementStolenMineralsUsingMagnet(int count);
	void userStat_incrementDestroyedMineralsUsingBombs(int count);
	void userStat_incrementLongRangeKills(int count);

	void update(float dt);
	
	void imguiProperties();

	StatsManager();
};