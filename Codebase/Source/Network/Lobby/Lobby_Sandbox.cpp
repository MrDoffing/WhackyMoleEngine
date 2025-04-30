#include "pch.h"
#include "Lobby_Sandbox.h"
#include "Network.h"

void Lobby_Sandbox::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	m_lobbyCreated = true;
	m_activeLobbyCreationInfo = lobbyCreationInfo;

	// Setup settings
	LobbySettings settings;
	settings.lockedSettings = !lobbyCreationInfo.isCustom;
	settings.gamemode = lobbyCreationInfo.gamemode;
	settings.playerCapacity = lobbyCreationInfo.playerCapacity;
	m_lobbySettings = settings;

	// Setup lobby teams
	m_lobbyTeams.clear();
	GameModeInfo gamemodeInfo = GAME_MODE_INFO[(uint8_t)m_lobbySettings.gamemode];
	m_lobbyTeams.resize(gamemodeInfo.teamCapacity);
	for (size_t i = 0; i < m_lobbyTeams.size(); i++)
		m_lobbyTeams[i].m_teamColor = (TeamVariables::ColorType)i;

	// Add local player
	LobbyPlayerInfo localPlayer = LobbyPlayerInfo(this->getSteamId());
	localPlayer.m_name = str2wstr(Network::getInstance()->getName());
	localPlayer.m_isBot = false;
	localPlayer.m_readyState = true;
	localPlayer.m_teamIndex = 0;
	localPlayer.m_playerColor = m_lobbyTeams[localPlayer.m_teamIndex].m_teamColor;
	m_lobbyPlayers.push_back(localPlayer);

	m_lobbyTeams[localPlayer.m_teamIndex].m_players.push_back(localPlayer.m_steamId);

	// add bots
	const size_t nrOfBots = 4;
	for (size_t i = 0; i < nrOfBots; i++)
	{
		LobbyPlayerInfo bot = LobbyPlayerInfo(k_steamIDNil);
		bot.m_isBot = true;
		bot.m_name = L"Bot " + std::to_wstring(i);
		bot.m_readyState = true;
		bot.m_teamIndex = 1 + (i % ((int)m_lobbyTeams.size() - 1));
		bot.m_playerColor = m_lobbyTeams[bot.m_teamIndex].m_teamColor;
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

LobbyStatus Lobby_Sandbox::getStatus() const
{
	return LobbyStatus::Healthy;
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

std::vector<LobbyTeamInfo> Lobby_Sandbox::getLobbyTeams() const
{
	return m_lobbyTeams;
}
