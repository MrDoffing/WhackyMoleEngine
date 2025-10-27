#pragma once

enum class MatchmakingState
{
	Idle,
	Searching,
	ConnectingToLobby,
	WaitingForPlayers,
	WaitingForMatch,
	WaitingForMatchFinish
};

class I_Matchmaking {
public:
	/* Matchmaking Interface */
	virtual void setFilterSettings(const MatchmakingFilterSettings& filter) = 0;
	virtual void startMatchmaking() = 0;
	virtual void stopMatchmaking() = 0;
	virtual MatchmakingState getMatchmakingState() const = 0;
	virtual std::wstring getMatchmakingFeedback() const = 0;
	virtual float getMatchmakingDuration() const = 0;
};