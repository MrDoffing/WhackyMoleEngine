#pragma once
#include "isteamuserstats.h"
#include "isteamuser.h"

class IOSteamStats {
private:
	const bool m_printSteamCallbacks = true;
	bool m_userStatsReceived = false;

private: /* STEAM CALLBACKS */
	STEAM_CALLBACK(IOSteamStats, OnUserStatsReceived, UserStatsReceived_t);
	STEAM_CALLBACK(IOSteamStats, OnUserStatsStored, UserStatsStored_t);
	STEAM_CALLBACK(IOSteamStats, OnUserAchievementStored, UserAchievementStored_t);

private: /* PRIVATE FUNCTIONS */
	bool isInterfaceUnavailable() const;

public:

	void requestCurrentStats();
	bool isUserStatsReceived() const;

	void setStat(const std::string& apiName, int32 data);
	void setStat(const std::string& apiName, float data);
	bool getStat(const std::string& apiName, int32& value) const;
	bool getStat(const std::string& apiName, float& value) const;

	/* Unlocks achievement */
	void setAchievement(const std::string& apiName);
	/* Returns true if achievement is unlocked */
	bool getAchievement(const std::string& apiName) const;

	/* Shall be called to upload stats/achievements */
	void storeStats();
	/* Dev only! Does nothing when DEV_MODE=false */
	void resetAllStats(bool achievementsToo);

	void imguiProperties();

};