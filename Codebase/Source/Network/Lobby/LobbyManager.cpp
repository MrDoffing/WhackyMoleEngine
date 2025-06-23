#include "pch.h"
#include "LobbyManager.h"

#include "Lobby_None.h"
#include "Lobby_Sandbox.h"
#include "Lobby_Online.h"
#include "Lobby_Tutorial.h"

I_Lobby& LobbyManager::getActive() const
{
	return *m_lobbyTypes[(int)m_type];
}

void LobbyManager::OnGameLobbyJoinRequest(GameLobbyJoinRequested_t* pCallback) {
	if (getType() == LobbyType::Online) {
		// If we are already in a lobby, leave and join new one
		leaveLobby();
	}

	// Handle the lobby join request
	const CLobbyID lobbyId = pCallback->m_steamIDLobby;
	joinLobby(lobbyId);
}

bool LobbyManager::isConnectedToLobby() const
{
	return getActive().isInLobby();
}

LobbyType LobbyManager::getType() const
{
	return m_type;
}

I_LobbyCom& LobbyManager::getLobby() const
{
	return getActive();
}

void LobbyManager::joinLobby(CLobbyID id)
{
	if (m_type != LobbyType::None)
		leaveLobby(); // leave if already in lobby

	m_type = LobbyType::Online;
	getActive().joinLobby(id);
}

void LobbyManager::leaveLobby()
{
	getActive().leaveLobby(); // leave previous lobby type
	m_type = LobbyType::None;
}

void LobbyManager::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	if (m_type != LobbyType::None)
		leaveLobby(); // leave if already in lobby

	m_type = LobbyType::Online;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::createLobby_Sandbox()
{
	if (m_type != LobbyType::None)
		leaveLobby(); // leave if already in lobby

	LobbyCreationInfo lobbyCreationInfo;
	lobbyCreationInfo.gamemode = GameModeType::FFA8P;
	lobbyCreationInfo.isCustom = true;
	lobbyCreationInfo.isPrivate = true;
	lobbyCreationInfo.name = L"Sandbox";
	lobbyCreationInfo.playerCapacity = 1;

	m_type = LobbyType::Sandbox;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::createLobby_Tutorial()
{
	if (m_type != LobbyType::None)
		leaveLobby(); // leave if already in lobby

	LobbyCreationInfo lobbyCreationInfo;
	lobbyCreationInfo.gamemode = GameModeType::FFA8P;
	lobbyCreationInfo.isCustom = false;
	lobbyCreationInfo.isPrivate = true;
	lobbyCreationInfo.name = L"Tutorial";
	lobbyCreationInfo.playerCapacity = 1;

	m_type = LobbyType::Tutorial;
	getActive().createLobby(lobbyCreationInfo);
}

void LobbyManager::update(double dt)
{
	getActive().update(dt);
}

LobbyManager::LobbyManager()
{
	for (size_t i = 0; i < m_lobbyTypes.size(); i++) {
		switch ((LobbyType)i)
		{
		case LobbyType::Sandbox:
			m_lobbyTypes[i] = std::make_unique<Lobby_Sandbox>();
			break;
		case LobbyType::Online:
			m_lobbyTypes[i] = std::make_unique<Lobby_Online>();
			break;
		case LobbyType::Tutorial:
			m_lobbyTypes[i] = std::make_unique<Lobby_Tutorial>();
			break;
		default:
			m_lobbyTypes[i] = std::make_unique<Lobby_None>();
			break;
		}
	}
}