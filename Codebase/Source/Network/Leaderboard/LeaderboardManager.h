#pragma once
#include "isteamuserstats.h"
#include "isteamfriends.h"
#include "LeaderboardQuery.h"

typedef uint64 LeaderboardHandle; // 0 is invalid, otherwise index + 1 in m_leaderboards vector.

class LeaderboardManager
{
private:
	std::vector<LeaderboardQuery*> m_leaderboards;

private:
	LeaderboardQuery* getLeaderboard(LeaderboardHandle handle);

public:

	LeaderboardHandle findLeaderboard(std::string leaderboardName);

	I_Leaderboard& get(LeaderboardHandle leaderboardHandle);

	void uploadScore(std::string leaderboardName, int score, bool forceUpdate = false, const std::vector<int32>& scoreDetails = std::vector<int32>()) {
		LeaderboardHandle leaderboardHandle = findLeaderboard(leaderboardName);
		LeaderboardQuery* leaderboard = getLeaderboard(leaderboardHandle);
		if (leaderboard)
			leaderboard->requestUploadScore(score, forceUpdate, scoreDetails);
	}

};