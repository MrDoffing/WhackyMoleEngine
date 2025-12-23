#include "pch.h"
#include "LeaderboardManager.h"

LeaderboardQuery* LeaderboardManager::getLeaderboard(LeaderboardHandle handle)
{
	if (handle == 0 || handle > m_leaderboards.size())
		return nullptr;
	return m_leaderboards[handle - 1];
}

LeaderboardHandle LeaderboardManager::findLeaderboard(std::string leaderboardName)
{
	auto iter = std::find_if(m_leaderboards.begin(), m_leaderboards.end(), [&](const LeaderboardQuery* query) { return query->getName() == leaderboardName; });
	if (iter != m_leaderboards.end()) {
		int idx = (int)(iter - m_leaderboards.begin()); // index in vector
		return (LeaderboardHandle)(idx + 1);
	}
	else {
		SteamAPICall_t call = SteamUserStats()->FindLeaderboard(leaderboardName.c_str());
		LeaderboardQuery* query = new LeaderboardQuery(leaderboardName, call);
		m_leaderboards.push_back(query);
		return (LeaderboardHandle)m_leaderboards.size();
	}
}

I_Leaderboard& LeaderboardManager::get(LeaderboardHandle leaderboardHandle)
{
	LeaderboardQuery* query = getLeaderboard(leaderboardHandle);
	if (query)
		return *query;
	else {
		static I_Leaderboard dummy;
		return dummy;
	}
}
