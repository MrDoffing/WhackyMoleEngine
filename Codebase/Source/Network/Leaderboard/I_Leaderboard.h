#pragma once
#include "isteamuser.h"

struct LeaderboardEntry {
	CSteamID m_steamIDUser;
	std::string m_name;
	int m_globalRank;
	int m_score;
	std::vector<int32> m_scoreDetails;
};

class I_Leaderboard {
private:
	I_Leaderboard(const I_Leaderboard&) = delete;
	I_Leaderboard& operator=(const I_Leaderboard&) = delete;

public:
	virtual bool isFound() const { return false; };
	virtual const std::string& getName() const { static std::string dummy; return dummy; };
	virtual bool isWaitingForEntries() const { return false; };
	virtual const std::vector<LeaderboardEntry>& getEntries() const { static std::vector<LeaderboardEntry> dummy; return dummy; };

	virtual void downloadLeaderboardEntries_global(int rangeStart, int rangeEnd) {}
	virtual void downloadLeaderboardEntries_friends() {}
	virtual void downloadLeaderboardEntries_globalAroundUser(int rangeStart, int rangeEnd) {}

	virtual void uploadScore(int score, bool forceUpdate = false, const std::vector<int32>& scoreDetails = std::vector<int32>()) {}

	virtual ~I_Leaderboard() {}
	I_Leaderboard() = default;
};