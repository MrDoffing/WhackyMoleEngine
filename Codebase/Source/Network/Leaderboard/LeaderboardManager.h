#pragma once
#include "isteamuserstats.h"
#include "isteamfriends.h"

struct LeaderboardEntry {
	CSteamID m_steamIDUser;
	std::string m_name;
	int m_globalRank;
	int m_score;
};;

class I_Leaderboard {
private:
	I_Leaderboard(const I_Leaderboard&) = delete;
	I_Leaderboard& operator=(const I_Leaderboard&) = delete;

public:
	virtual bool isFound() const { return false; };
	virtual const std::string& getName() const { return ""; };
	virtual bool isWaitingForEntries() const { return false; };
	virtual const std::vector<LeaderboardEntry>& getEntries() const { static std::vector<LeaderboardEntry> dummy; return dummy; };

	virtual void downloadLeaderboardEntries_global(int rangeStart, int rangeEnd) {}
	virtual void downloadLeaderboardEntries_friends(int rangeStart, int rangeEnd) {}
	virtual void downloadLeaderboardEntries_globalAroundUser(int rangeStart, int rangeEnd) {}

	virtual void uploadScore(int score, bool forceUpdate = false) {}

	virtual ~I_Leaderboard() {}
	I_Leaderboard() = default;
};

namespace { /* Private Namespace */
	class LeaderboardQuery : public I_Leaderboard {
	private:
		std::string m_leaderboardName;
		SteamLeaderboard_t m_leaderboardHandle = 0;
		int m_leaderboardEntryCount = 0;

		std::vector<LeaderboardEntry> m_entries;

	private:

		CCallResult< LeaderboardQuery, LeaderboardFindResult_t > m_LeaderboardFindResultCallback;
		void OnLeaderboardFindResult(LeaderboardFindResult_t* pCallback, bool bIOFailure) {
			if (pCallback->m_bLeaderboardFound && !bIOFailure) {
				m_leaderboardHandle = pCallback->m_hSteamLeaderboard;
				m_leaderboardEntryCount = SteamUserStats()->GetLeaderboardEntryCount(m_leaderboardHandle);
				LOG_MESSAGE("Found leaderboard with handle: " + std::to_string(m_leaderboardHandle) + " with " + std::to_string(m_leaderboardEntryCount) + " entries.");
			}
			else {
				LOG_WARNING("Failed finding leaderboard!");
			}
		}

		CCallResult< LeaderboardQuery, LeaderboardScoresDownloaded_t > m_LeaderboardScoresDownloadedCallback;
		void OnLeaderboardScoresDownloaded(LeaderboardScoresDownloaded_t* pCallback, bool bIOFailure) {
			if(bIOFailure || pCallback->m_hSteamLeaderboardEntries == 0)
				LOG_WARNING("Failed downloading leaderboard scores!");

			for (size_t i = 0; i < pCallback->m_cEntryCount; i++)
			{
				LeaderboardEntry_t steamLeaderboardEntry;
				SteamUserStats()->GetDownloadedLeaderboardEntry(pCallback->m_hSteamLeaderboardEntries, i, &steamLeaderboardEntry, nullptr, 0);
				LeaderboardEntry userEntry;
				userEntry.m_steamIDUser = steamLeaderboardEntry.m_steamIDUser;
				userEntry.m_globalRank = steamLeaderboardEntry.m_nGlobalRank;
				userEntry.m_score = steamLeaderboardEntry.m_nScore;
				userEntry.m_name = SteamFriends()->GetFriendPersonaName(userEntry.m_steamIDUser);
				m_entries.push_back(userEntry);
			}
		}

		CCallResult< LeaderboardQuery, LeaderboardScoreUploaded_t > m_LeaderboardScoreUploadedCallback;
		void OnLeaderboardScoreUploaded(LeaderboardScoreUploaded_t* pCallback, bool bIOFailure) {
			if (bIOFailure || !pCallback->m_bSuccess)
				LOG_WARNING("Failed uploading leaderboard score!");
			LOG_MESSAGE("Uploaded score: " + std::to_string(pCallback->m_nScore) + " to leaderboard: " + m_leaderboardName);
		}

		void downloadLeaderboardEntries(ELeaderboardDataRequest request, int rangeStart, int rangeEnd) {
			if (isFound()) {
				m_entries.clear();
				SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(m_leaderboardHandle, request, rangeStart, rangeEnd);
				m_LeaderboardScoresDownloadedCallback.Set(call, this, &LeaderboardQuery::OnLeaderboardScoresDownloaded);
			}
		}

	public:

		bool isFound() const { return m_leaderboardHandle != 0; };
		const std::string& getName() const override { return m_leaderboardName; }
		bool isWaitingForEntries() const override { return m_LeaderboardScoresDownloadedCallback.IsActive(); }
		const std::vector<LeaderboardEntry>& getEntries() const override { return m_entries; }

		void downloadLeaderboardEntries_global(int rangeStart, int rangeEnd) { downloadLeaderboardEntries(ELeaderboardDataRequest::k_ELeaderboardDataRequestGlobal, rangeStart, rangeEnd); }
		void downloadLeaderboardEntries_friends(int rangeStart, int rangeEnd) { downloadLeaderboardEntries(ELeaderboardDataRequest::k_ELeaderboardDataRequestFriends, rangeStart, rangeEnd); }
		void downloadLeaderboardEntries_globalAroundUser(int rangeStart, int rangeEnd) { downloadLeaderboardEntries(ELeaderboardDataRequest::k_ELeaderboardDataRequestGlobalAroundUser, rangeStart, rangeEnd); }

		void uploadScore(int score, bool forceUpdate = false) override {
			const ELeaderboardUploadScoreMethod method = (forceUpdate ? k_ELeaderboardUploadScoreMethodForceUpdate : k_ELeaderboardUploadScoreMethodKeepBest);
			SteamAPICall_t call = SteamUserStats()->UploadLeaderboardScore(m_leaderboardHandle, method, score, nullptr, 0);
			m_LeaderboardScoreUploadedCallback.Set(call, this, &LeaderboardQuery::OnLeaderboardScoreUploaded);
		}

		LeaderboardQuery(std::string leaderboardName, SteamAPICall_t findResultCall) : m_leaderboardName(leaderboardName) {
			m_LeaderboardFindResultCallback.Set(findResultCall, this, &LeaderboardQuery::OnLeaderboardFindResult);
		}
		~LeaderboardQuery() {
			m_LeaderboardFindResultCallback.Cancel();
			m_LeaderboardScoresDownloadedCallback.Cancel();
			m_LeaderboardScoreUploadedCallback.Cancel();
		}
	};
}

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

};