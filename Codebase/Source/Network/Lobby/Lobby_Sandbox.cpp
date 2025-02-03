#include "pch.h"
#include "Lobby_Sandbox.h"
#include "Network.h"

void Lobby_Sandbox::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	m_lobbyCreated = true;
	m_activeLobbyCreationInfo = lobbyCreationInfo;

	LobbySettings settings;
	settings.lockedSettings = !lobbyCreationInfo.isCustom;
	settings.teams = (lobbyCreationInfo.gamemode == GameModeType::Teams);
	settings.playerCapacity = lobbyCreationInfo.playerCapacity;
	setLobbySettings(settings);

	LobbyPlayerInfo localPlayer = LobbyPlayerInfo(this->getSteamId());
	localPlayer.m_name = str2wstr(Network::getInstance()->getName());
	localPlayer.m_isBot = false;
	localPlayer.m_readyState = true;
	localPlayer.setTeam(0);
	m_lobbyPlayers.push_back(localPlayer);

	const size_t nrOfBots = 4;
	for (size_t i = 0; i < nrOfBots; i++)
	{
		LobbyPlayerInfo bot = LobbyPlayerInfo(k_steamIDNil);
		bot.m_isBot = true;
		bot.m_name = L"Bot " + std::to_wstring(i);
		bot.m_readyState = true;
		bot.setTeam(i + 1);
		m_botPlayers.push_back(bot);
	}
}

void Lobby_Sandbox::leaveLobby()
{
	clear();
}

void Lobby_Sandbox::clear()
{
	m_lobbyCreated = false;
	m_lobbyPlayers.clear();
	m_botPlayers.clear();
	m_activeLobbyCreationInfo = LobbyCreationInfo();
	m_lobbySettings = LobbySettings();
}

std::string Lobby_Sandbox::getLobbyName() const
{
	return wstr2str(m_activeLobbyCreationInfo.name);
}

LobbyState Lobby_Sandbox::getLobbyState() const
{
	return LobbyState::Setup;
}

const LobbySettings& Lobby_Sandbox::getLobbySettings() const
{
	return m_lobbySettings;
}

void Lobby_Sandbox::setLobbySettings(const LobbySettings& settings)
{
	m_lobbySettings = settings;
}

CSteamID Lobby_Sandbox::getLobbyOwner() const
{
	return getSteamId();
}

bool Lobby_Sandbox::isLobbyOwner() const
{
	return true;
}

bool Lobby_Sandbox::isInLobby() const
{
	return m_lobbyCreated;
}

std::vector<LobbyPlayerInfo> Lobby_Sandbox::getLobbyPlayers() const
{
	std::vector<LobbyPlayerInfo> players;
	players.reserve(m_lobbyPlayers.size() + m_botPlayers.size());
	for (auto& player : m_lobbyPlayers)
		players.push_back(player);
	for (auto& player : m_botPlayers)
		players.push_back(player);
	return players;
}

LobbyPlayerInfo* Lobby_Sandbox::getLobbyPlayer(CSteamID steamId)
{
	for (size_t i = 0; i < m_lobbyPlayers.size(); i++)
	{
		if (m_lobbyPlayers[i].m_steamId == steamId)
		{
			return &m_lobbyPlayers[i];
		}
	}
	return nullptr;
}
