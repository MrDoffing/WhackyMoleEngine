#pragma once
#include "I_Lobby.h"
#include "LobbyCommon.h"
#include "EventListener.h"

class Lobby_Sandbox : public I_Lobby, EventListener
{
private:
	bool m_lobbyCreated = false;

	LobbyBasic m_lobby;

	LobbyCreationInfo m_activeLobbyCreationInfo;

	LobbyState m_lobbyState = LobbyState::Setup;

	const float m_countdownDuration = 4.f;
	float m_countdownTimer = m_countdownDuration;

private:
	void clear();

	void startMatch();

	void fixPlayerTeams();

	void onEvent(const Event* e) override;

public:
	std::string getLobbyName() const override;
	CLobbyID getLobbyId() const override;
	LobbyState getLobbyState() const override;
	const LobbySettings& getLobbySettings() const override;
	bool isSettingsLocked() const override;
	bool isCountdownActive() const override;
	size_t getCountdown() const override;

	CSteamID getLobbyOwner() const override;
	bool isLobbyOwner() const override;
	bool isInLobby() const override;
	LobbyStatus getStatus() const override;
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const override;
	LobbyPlayerInfo* getLobbyPlayer(CSteamID steamId) override;
	std::vector<LobbyTeamInfo> getLobbyTeams() const override;

	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override;
	void joinLobby(CLobbyID lobbyId) override {}
	void leaveLobby() override;

	void update(double dt) override;

	/* Public Lobby Messages */

	void requestTimeLimit(size_t duration) override {}
	void requestTeam(int teamIndex) override;
	void requestColor(TeamVariables::ColorType color) override;
	void requestReadyState(bool readyState) override;
	void requestBot() override;
	void requestSettings(const LobbySettings& settings) override;

	/* --------------------- */

	Lobby_Sandbox();
};
