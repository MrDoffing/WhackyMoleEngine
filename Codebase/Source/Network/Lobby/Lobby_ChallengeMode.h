#pragma once
#include "I_LobbyMatch.h"
#include "LobbyCommon.h"
#include "EventListener.h"
#include <string>

class Lobby_ChallengeMode : public I_LobbyMatch, EventListener
{
private:
	bool m_lobbyCreated = false;

	LobbyBasic m_lobby;

	LobbyCreationInfo m_activeLobbyCreationInfo;

	LobbyState m_lobbyState = LobbyState::Setup;

	const float m_countdownDuration = 3.f;
	float m_countdownTimer = m_countdownDuration;

private:
	void clear();

	void startMatch();

	void fixPlayerTeams();

	void onEvent(const Event* e) override;

public:
	std::string getLobbyName() const override;
	LobbyState getLobbyState() const override;
	const LobbySettings& getLobbySettings() const override;
	bool isSettingsLocked() const override;
	bool isCountdownActive() const override;
	size_t getCountdown() const override;

	CSteamID getLobbyOwner() const override;
	bool isLobbyOwner() const override;
	bool isInLobby() const override;
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const override;
	bool getLobbyPlayer(CSteamID steamId, LobbyPlayerInfo& player) const override;
	std::vector<LobbyTeamInfo> getLobbyTeams() const override;

	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override;
	void joinLobby(CLobbyID lobbyId) override {}
	void leaveLobby() override;

	void update(float dt) override;

	/* Public Lobby Messages */

	void requestTimeLimit(size_t duration) override {}
	void requestTeam(int teamIndex) override {}
	void requestColor(TeamVariables::ColorType color) override;
	void requestReadyState(bool readyState) override;
	void requestBot() override {}
	void requestSettings(const LobbySettings& settings) override {}
	void requestKickPlayer(CSteamID steamId) override {}
	void requestKickBot(std::wstring botName) override {}

	/* --------------------- */

	Lobby_ChallengeMode();
};
