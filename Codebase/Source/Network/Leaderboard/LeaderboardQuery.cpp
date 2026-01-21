#include "pch.h"
#include "LeaderboardQuery.h"
#include "isteamfriends.h"

void LeaderboardQuery::OnLeaderboardFindResult(LeaderboardFindResult_t* pCallback, bool bIOFailure)
{
	if (pCallback->m_bLeaderboardFound && !bIOFailure) {
		m_leaderboardHandle = pCallback->m_hSteamLeaderboard;
		m_leaderboardEntryCount = SteamUserStats()->GetLeaderboardEntryCount(m_leaderboardHandle);
		ErrorLogger::log("Found leaderboard with handle: " + std::to_string(m_leaderboardHandle) + " with " + std::to_string(m_leaderboardEntryCount) + " entries.");
		// upload score if requested
		if (m_uploadRequest.has_value()) {
			uploadScore(m_uploadRequest->score, m_uploadRequest->forceUpdate, m_uploadRequest->scoreDetails);
			m_uploadRequest.reset();
		}
	}
	else {
		ErrorLogger::logWarning("Failed finding leaderboard!");
	}
}

void LeaderboardQuery::OnLeaderboardScoresDownloaded(LeaderboardScoresDownloaded_t* pCallback, bool bIOFailure)
{
	if (bIOFailure || pCallback->m_hSteamLeaderboardEntries == 0)
		ErrorLogger::logWarning("Failed downloading leaderboard scores!");
	else {
		for (int i = 0; i < pCallback->m_cEntryCount; i++)
		{
			LeaderboardEntry_t steamLeaderboardEntry;
			std::vector<int32> scoreDetails;
			scoreDetails.resize(k_cLeaderboardDetailsMax);
			SteamUserStats()->GetDownloadedLeaderboardEntry(pCallback->m_hSteamLeaderboardEntries, i, &steamLeaderboardEntry, scoreDetails.data(), (int)scoreDetails.size());
			LeaderboardEntry userEntry;
			userEntry.m_steamIDUser = steamLeaderboardEntry.m_steamIDUser;
			userEntry.m_globalRank = steamLeaderboardEntry.m_nGlobalRank;
			userEntry.m_score = steamLeaderboardEntry.m_nScore;
			userEntry.m_name = SteamFriends()->GetFriendPersonaName(userEntry.m_steamIDUser);
			userEntry.m_scoreDetails = scoreDetails;
			userEntry.m_scoreDetails.resize(steamLeaderboardEntry.m_cDetails); // shrink to fit size
			m_entries.push_back(userEntry);
		}
	}
}

void LeaderboardQuery::OnLeaderboardScoreUploaded(LeaderboardScoreUploaded_t* pCallback, bool bIOFailure)
{
	if (bIOFailure || !pCallback->m_bSuccess)
		ErrorLogger::logWarning("Failed uploading leaderboard score!");
	else
		ErrorLogger::log("Uploaded score: " + std::to_string(pCallback->m_nScore) + " to leaderboard: " + m_leaderboardName);
}

void LeaderboardQuery::downloadLeaderboardEntries(ELeaderboardDataRequest request, int rangeStart, int rangeEnd)
{
	if (isFound()) {
		m_entries.clear();
		SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(m_leaderboardHandle, request, rangeStart, rangeEnd);
		m_LeaderboardScoresDownloadedCallback.Set(call, this, &LeaderboardQuery::OnLeaderboardScoresDownloaded);
	}
}

void LeaderboardQuery::uploadScore(int score, bool forceUpdate, const std::vector<int32>& scoreDetails)
{
	if (scoreDetails.size() > k_cLeaderboardDetailsMax) {
		ErrorLogger::logWarning("Score details exceeds capacity! (" + std::to_string(scoreDetails.size()) + "/" + std::to_string(k_cLeaderboardDetailsMax) + ")");
	}
	const ELeaderboardUploadScoreMethod method = (forceUpdate ? k_ELeaderboardUploadScoreMethodForceUpdate : k_ELeaderboardUploadScoreMethodKeepBest);
	SteamAPICall_t call = SteamUserStats()->UploadLeaderboardScore(m_leaderboardHandle, method, score, scoreDetails.data(), (int)min(scoreDetails.size(), k_cLeaderboardDetailsMax));
	m_LeaderboardScoreUploadedCallback.Set(call, this, &LeaderboardQuery::OnLeaderboardScoreUploaded);
}

void LeaderboardQuery::requestUploadScore(int score, bool forceUpdate, const std::vector<int32>& scoreDetails)
{
	if (isFound())
		uploadScore(score, forceUpdate, scoreDetails);
	else {
		m_uploadRequest = UploadRequest{ score, forceUpdate, scoreDetails };
	}
}

LeaderboardQuery::LeaderboardQuery(std::string leaderboardName, SteamAPICall_t findResultCall)
	: m_leaderboardName(leaderboardName)
{
	m_LeaderboardFindResultCallback.Set(findResultCall, this, &LeaderboardQuery::OnLeaderboardFindResult);
}

LeaderboardQuery::~LeaderboardQuery()
{
	m_LeaderboardFindResultCallback.Cancel();
	m_LeaderboardScoresDownloadedCallback.Cancel();
	m_LeaderboardScoreUploadedCallback.Cancel();
}
