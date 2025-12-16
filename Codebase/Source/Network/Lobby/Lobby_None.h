#pragma once
#include "I_LobbyMatch.h"
#include "LobbyCommon.h"

class Lobby_None : public I_LobbyMatch
{
private:
	LobbySettings m_settings;

public:
	std::string getLobbyName() const override { return "INVALID LOBBY"; }
	LobbyState getLobbyState() const override { return LobbyState::Setup; }
	const LobbySettings& getLobbySettings() const override { return m_settings; }
	bool isSettingsLocked() const override { return true; };
	bool isCountdownActive() const override { return false; }
	size_t getCountdown() const override { return 0; }

	CSteamID getLobbyOwner() const override { return getSteamId(); }
	bool isLobbyOwner() const override { return false; }
	bool isInLobby() const override { return false; }
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const override { return std::vector<LobbyPlayerInfo>(); }
	bool getLobbyPlayer(CSteamID steamId, LobbyPlayerInfo& player) const override { return false; }
	std::vector<LobbyTeamInfo> getLobbyTeams() const override { return std::vector<LobbyTeamInfo>(); }

	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override {}
	void joinLobby(CLobbyID lobbyId) override {}
	void leaveLobby() override {}

	void update(float dt) override {}

	/* Public Lobby Messages */

	void requestTimeLimit(size_t duration) override {}
	void requestTeam(int teamIndex) override {}
	void requestColor(TeamVariables::ColorType color) override {}
	void requestReadyState(bool readyState) override {}
	void requestBot() override {}
	void requestSettings(const LobbySettings& settings) override {}
	void requestKickPlayer(CSteamID steamId) override {}
	void requestKickBot(std::wstring botName) override {}

	/* --------------------- */

};
