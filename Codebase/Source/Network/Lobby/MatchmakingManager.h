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
	LobbyListManager m_lobbyListManager;
	MatchmakingFilterSettings m_filterSettings;

	CLobbyID m_lobbyId = k_steamIDNil; // steam lobby id of joined lobby

	std::vector<CLobbyID> m_lobbyBlacklist;

	float m_matchmakingDuration = 0.f; // seconds in matchmaking
	float m_waitingForPlayersTimer = 0.f;
	const float m_waitingForPlayersTimerTimeout = 30.f; // in seconds
	const float m_lobbyTimeLimit = 10.f; // in seconds. How long until lobby auto starts match
	const int m_minimumPlayersToStartLobby = 1; // amount of players needed to move players to active lobby.

	bool m_receivedStartMatchEvent = false;

	MatchmakingState m_state = MatchmakingState::Idle;

	std::wstring m_matchmakingFeedback;

private:

	void onEvent(const Event* e) override;

	GameModeType pickRandomGamemodeFromFilter(const MatchmakingFilterSettings& filter) const;

	static std::string toReadableTime(int seconds);

	void reset();

public:

	void setFilterSettings(const MatchmakingFilterSettings& filter);
	void startMatchmaking();
	void stopMatchmaking();

	void update(double dt);

	MatchmakingState getState() const;
	std::wstring getMatchmakingFeedback() const;
	float getMatchmakingDuration() const;

	MatchmakingManager(LobbyManager* pLobbyManager);
	~MatchmakingManager();
};