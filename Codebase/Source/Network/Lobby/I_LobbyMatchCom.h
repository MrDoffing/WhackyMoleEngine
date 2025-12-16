#pragma once
#include "LobbyCommon.h"

class I_LobbyMatchCom
{
public:
	virtual std::string getLobbyName() const = 0;
	virtual LobbyState getLobbyState() const = 0;
	virtual const LobbySettings& getLobbySettings() const = 0;
	virtual bool isSettingsLocked() const = 0;
	virtual bool isCountdownActive() const = 0;
	virtual size_t getCountdown() const = 0;

	virtual CSteamID getLobbyOwner() const = 0;
	virtual bool isLobbyOwner() const = 0;
	virtual std::vector<LobbyPlayerInfo> getLobbyPlayers() const = 0;
	virtual bool getLobbyPlayer(CSteamID steamId, LobbyPlayerInfo& player) const = 0;
	virtual std::vector<LobbyTeamInfo> getLobbyTeams() const = 0;

	/* Public Lobby Messages */

	virtual void requestTimeLimit(size_t duration) = 0; // only lobby owner can call this
	virtual void requestTeam(int teamIndex) = 0;
	virtual void requestColor(TeamVariables::ColorType color) = 0;
	virtual void requestReadyState(bool readyState) = 0;
	virtual void requestBot() = 0;
	virtual void requestSettings(const LobbySettings& settings) = 0;
	virtual void requestKickPlayer(CSteamID steamId) = 0;
	virtual void requestKickBot(std::wstring botName) = 0;

	/* --------------------- */
};
