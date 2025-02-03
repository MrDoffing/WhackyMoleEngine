#pragma once
#include "I_Lobby.h"
#include "LobbyCommon.h"

class Lobby_Sandbox : public I_Lobby
{
private:
	bool m_lobbyCreated = false;
	std::vector<LobbyPlayerInfo> m_lobbyPlayers;
	std::vector<LobbyPlayerInfo> m_botPlayers;

	LobbyCreationInfo m_activeLobbyCreationInfo;
	LobbySettings m_lobbySettings;

private:
	void clear();

public:
	std::string getLobbyName() const override;
	LobbyState getLobbyState() const override;
	const LobbySettings& getLobbySettings() const override;
	void setLobbySettings(const LobbySettings& settings) override;

	CSteamID getLobbyOwner() const override;
	bool isLobbyOwner() const override;
	bool isInLobby() const override;
	std::vector<LobbyPlayerInfo> getLobbyPlayers() const override;
	LobbyPlayerInfo* getLobbyPlayer(CSteamID steamId) override;

	void createLobby(const LobbyCreationInfo& lobbyCreationInfo) override;
	void joinLobby(CLobbyID lobbyId) override {}
	void leaveLobby() override;

	void update(double dt) override {}

	/* Public Lobby Messages */

	void requestTeam(int teamIndex) override {}
	void requestReadyState(bool readyState) override {}
	void requestBot() override {}

	/* --------------------- */

};
