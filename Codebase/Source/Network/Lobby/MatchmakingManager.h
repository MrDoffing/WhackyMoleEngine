#pragma once
#include "Network.h"
#include "LobbyListManager.h"
#include "EventListener.h"

enum class MatchmakingState
{
	Idle,
	Searching,
	ConnectingToLobby,
	WaitingForPlayers,
	WaitingForMatch,
};

class MatchmakingManager : EventListener
{
private:
	const bool m_enableDebugging = true;
	bool m_autoRequeueEnabled = false;
	bool m_autoRequeue = false;
	LobbyListManager m_lobbyListManager;
	MatchmakingFilterSettings m_filterSettings;

	CLobbyID m_lobbyId = k_steamIDNil; // steam lobby id of joined lobby

	std::vector<CLobbyID> m_lobbyBlacklist;

	float m_matchmakingDuration = 0.f; // seconds in matchmaking
	float m_waitingForPlayersTimer = 0.f;
	const float m_waitingForPlayersTimerTimeout = 10.f; // in seconds

	bool m_receivedStartMatchEvent = false;


	MatchmakingState m_state = MatchmakingState::Idle;

	std::string m_matchmakingFeedback;

private:

	void onEvent(const Event* e) override;

	GameModeType pickRandomGamemodeFromFilter(const MatchmakingFilterSettings& filter) const;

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

	MatchmakingManager();
	~MatchmakingManager();
};