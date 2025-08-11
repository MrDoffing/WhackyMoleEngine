#pragma once

enum class MatchmakingState
{
	Idle,
	Searching,
	ConnectingToLobby,
	WaitingForPlayers,
	WaitingForMatch,
	AutoRequeue,
};

class I_Matchmaking {
public:
	/* Matchmaking Interface */
	virtual void setAutoRequeue(bool autoRequeue) = 0;
	virtual bool getAutoRequeue() const = 0;
	virtual void setFilterSettings(const MatchmakingFilterSettings& filter) = 0;
	virtual void startMatchmaking() = 0;
	virtual void stopMatchmaking() = 0;
	virtual MatchmakingState getMatchmakingState() const = 0;
	virtual std::string getMatchmakingFeedback() const = 0;
	virtual float getMatchmakingDuration() const = 0;
};