#pragma once
#include "I_Leaderboard.h"
#include "isteamuserstats.h"

class LeaderboardQuery : public I_Leaderboard {
private:
	std::string m_leaderboardName;
	SteamLeaderboard_t m_leaderboardHandle = 0;
	int m_leaderboardEntryCount = 0;

	std::vector<LeaderboardEntry> m_entries;

	// request upload score when found
	struct UploadRequest {
		int score = 0;
		bool forceUpdate = false;
		std::vector<int32> scoreDetails;
	};
	std::optional<UploadRequest> m_uploadRequest;

private:

	CCallResult< LeaderboardQuery, LeaderboardFindResult_t > m_LeaderboardFindResultCallback;
	void OnLeaderboardFindResult(LeaderboardFindResult_t* pCallback, bool bIOFailure);

	CCallResult< LeaderboardQuery, LeaderboardScoresDownloaded_t > m_LeaderboardScoresDownloadedCallback;
	void OnLeaderboardScoresDownloaded(LeaderboardScoresDownloaded_t* pCallback, bool bIOFailure);

	CCallResult< LeaderboardQuery, LeaderboardScoreUploaded_t > m_LeaderboardScoreUploadedCallback;
	void OnLeaderboardScoreUploaded(LeaderboardScoreUploaded_t* pCallback, bool bIOFailure);

	void downloadLeaderboardEntries(ELeaderboardDataRequest request, int rangeStart, int rangeEnd);

public:

	bool isFound() const { return m_leaderboardHandle != 0; };
	const std::string& getName() const override { return m_leaderboardName; }
	bool isWaitingForEntries() const override { return m_LeaderboardScoresDownloadedCallback.IsActive(); }
	const std::vector<LeaderboardEntry>& getEntries() const override { return m_entries; }

	void downloadLeaderboardEntries_global(int rangeStart, int rangeEnd) { downloadLeaderboardEntries(ELeaderboardDataRequest::k_ELeaderboardDataRequestGlobal, rangeStart, rangeEnd); }
	void downloadLeaderboardEntries_friends() { downloadLeaderboardEntries(ELeaderboardDataRequest::k_ELeaderboardDataRequestFriends, 0, 0); }
	void downloadLeaderboardEntries_globalAroundUser(int rangeStart, int rangeEnd) { downloadLeaderboardEntries(ELeaderboardDataRequest::k_ELeaderboardDataRequestGlobalAroundUser, rangeStart, rangeEnd); }

	void uploadScore(int score, bool forceUpdate = false, const std::vector<int32>& scoreDetails = std::vector<int32>()) override;
	void requestUploadScore(int score, bool forceUpdate = false, const std::vector<int32>&scoreDetails = std::vector<int32>());

	LeaderboardQuery(std::string leaderboardName, SteamAPICall_t findResultCall);
	~LeaderboardQuery();
};