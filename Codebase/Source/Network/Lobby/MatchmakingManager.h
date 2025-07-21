#pragma once
#include "I_Matchmaking.h"
#include "LobbyListManager.h"
#include "EventListener.h"

class LobbyManager; // Forward declaration

class MatchmakingManager : EventListener
{
private:
	LobbyManager* m_lobbyManager = nullptr;
	const bool m_enableDebugging = false;
	bool m_autoRequeueEnabled = false;
	LobbyListManager m_lobbyListManager;
	MatchmakingFilterSettings m_filterSettings;

	CLobbyID m_lobbyId = k_steamIDNil; // steam lobby id of joined lobby

	std::vector<CLobbyID> m_lobbyBlacklist;

	float m_matchmakingDuration = 0.f; // seconds in matchmaking
	float m_waitingForPlayersTimer = 0.f;
	const float m_waitingForPlayersTimerTimeout = 60.f; // in seconds
	const float m_lobbyTimeLimit = 30.f; // in seconds. How long until lobby auto starts match

	bool m_receivedStartMatchEvent = false;

	float m_autoRequeueTimer = 0.f;
	const float m_autoRequeueWaitTime = 6.f; // in seconds

	MatchmakingState m_state = MatchmakingState::Idle;

	std::string m_matchmakingFeedback;

private:

	void onEvent(const Event* e) override;

	GameModeType pickRandomGamemodeFromFilter(const MatchmakingFilterSettings& filter) const;

	static std::string toReadableTime(int seconds);

	void reset();

public:

	void setAutoRequeue(bool autoRequeue);
	bool getAutoRequeue() const;
	void setFilterSettings(const MatchmakingFilterSettings& filter);
	void startMatchmaking();
	void stopMatchmaking();

	void update(double dt);

	MatchmakingState getState() const;
	std::string getMatchmakingFeedback() const;
	float getMatchmakingDuration() const;

	MatchmakingManager(LobbyManager* pLobbyManager);
	~MatchmakingManager();
};