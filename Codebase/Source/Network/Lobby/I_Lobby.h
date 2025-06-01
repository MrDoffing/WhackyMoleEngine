#pragma once
#include "I_LobbyCom.h"
#include "isteamuser.h"

enum class LobbyStatus {
	Healthy,
	Broken
};

class I_Lobby : public I_LobbyCom
{
public:

	CSteamID getSteamId() const {
		if (SteamUser())
			return SteamUser()->GetSteamID();
		else
			return k_steamIDNil;
	}

	virtual bool isInLobby() const = 0;
	virtual LobbyStatus getStatus() const = 0;

	virtual void createLobby(const LobbyCreationInfo& lobbyCreationInfo) = 0;
	virtual void joinLobby(CLobbyID lobbyId) = 0;
	virtual void leaveLobby() = 0;

	virtual void update(double dt) = 0;
};
