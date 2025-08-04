#pragma once
#include "isteamuser.h"
#include "LobbyCommon.h"

enum class LobbyStatus {
	Healthy, // all is OK
	Partial, // lobby is created but is waiting to enter it.
	Broken, // lobby has received error
	Inactive // lobby doesnt exist
};
static std::string LobbyStatusAsString(LobbyStatus status) {
	switch (status) {
	case LobbyStatus::Healthy: return "Healthy";
	case LobbyStatus::Broken: return "Broken";
	default: return "Unknown";
	}
}

class I_Lobby
{
protected:
	// Group lobby ID
	CLobbyID m_lobbyId = k_steamIDNil;
	// Status of the group lobby
	LobbyStatus m_lobbyStatus = LobbyStatus::Inactive;

protected:
	void clear() {
		m_lobbyId = k_steamIDNil;
		m_lobbyStatus = LobbyStatus::Inactive;
	}

public:
	CLobbyID getLobbyId() const { return m_lobbyId; }
	LobbyStatus getStatus() const { return m_lobbyStatus; };
	CSteamID getSteamId() const { return (SteamUser() ? SteamUser()->GetSteamID() : k_steamIDNil); }
	virtual bool isInLobby() const { return m_lobbyId != k_steamIDNil; }
	CSteamID getLobbyOwner() const { return (SteamMatchmaking() ? SteamMatchmaking()->GetLobbyOwner(m_lobbyId) : k_steamIDNil); }
	bool isLobbyOwner() const { return getLobbyOwner() == getSteamId(); }

	virtual void createLobby(const LobbyCreationInfo& lobbyCreationInfo) = 0;
	virtual void joinLobby(CLobbyID lobbyId) = 0;
	virtual void leaveLobby() = 0;

	virtual void update(double dt) = 0;
};
