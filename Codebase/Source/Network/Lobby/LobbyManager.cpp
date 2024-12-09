#include "pch.h"
#include "LobbyManager.h"

#include "Lobby_None.h"
#include "Lobby_Sandbox.h"
#include "Lobby_Online.h"

bool LobbyManager::isConnectedToLobby() const
{
	return m_lobby.get() && m_lobby->isInLobby();
}

LobbyType LobbyManager::getType() const
{
	return m_type;
}

I_LobbyCom& LobbyManager::getLobby() const
{
	if (m_lobby.get() == nullptr)
		LOG_ERROR("Invalid lobby pointer!");
	return *m_lobby;
}

void LobbyManager::joinLobby(CLobbyID id)
{
	if (m_type != LobbyType::None) {
		LOG_WARNING("Tried joining online lobby. Lobby already exists!");
		return;
	}

	m_lobby = std::make_unique<Lobby_Online>();
	m_lobby->joinLobby(id);
	m_type = LobbyType::Online;
}

void LobbyManager::leaveLobby()
{
	if (m_lobby) {
		m_lobby->leaveLobby();
		m_lobby.reset();
	}
	m_lobby = std::make_unique<Lobby_None>();
	m_type = LobbyType::None;
}

void LobbyManager::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	if (m_type != LobbyType::None) {
		LOG_WARNING("Tried creating online lobby. Lobby already exists!");
		return;
	}

	m_lobby = std::make_unique<Lobby_Online>();
	m_lobby->createLobby(lobbyCreationInfo);
	m_type = LobbyType::Online;
}

void LobbyManager::createLobby_Sandbox()
{
	if (m_type != LobbyType::None) {
		LOG_WARNING("Tried creating sandbox lobby. Lobby already exists!");
		return;
	}

	LobbyCreationInfo lobbyCreationInfo;
	lobbyCreationInfo.gamemode = GameModeType::FreeForAll;
	lobbyCreationInfo.isCustom = false;
	lobbyCreationInfo.isPrivate = true;
	lobbyCreationInfo.name = L"Local Lobby";
	lobbyCreationInfo.playerCapacity = 1;

	m_lobby = std::make_unique<Lobby_Sandbox>();
	m_lobby->createLobby(lobbyCreationInfo);
	m_type = LobbyType::Sandbox;
}

void LobbyManager::update(double dt)
{
	if (m_lobby)
		m_lobby->update(dt);
}

LobbyManager::LobbyManager()
{
	m_lobby = std::make_unique<Lobby_None>();
}