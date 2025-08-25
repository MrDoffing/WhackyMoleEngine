#include "pch.h"
#include "Lobby_Sandbox.h"
#include "Network.h"
#include "GameplayEvents.h"
#include "UIEvents.h"

void Lobby_Sandbox::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	m_lobbyCreated = true;
	m_activeLobbyCreationInfo = lobbyCreationInfo;

	// Setup settings
	LobbySettings settings;
	settings.gamemode = lobbyCreationInfo.gamemode;
	m_lobby.m_lobbySettings = settings;

	// Setup lobby teams
	m_lobby.setupLobbyTeams();

	// Add local player
	LobbyPlayerInfo localPlayer = LobbyPlayerInfo(this->getSteamId());
	localPlayer.m_name = str2wstr(Network::getInstance()->getName());
	localPlayer.m_isBot = false;
	localPlayer.m_readyState = false;
	m_lobby.getTeamForNewPlayer(localPlayer.m_teamIndex, localPlayer.m_playerColor);
	m_lobby.addPlayer(localPlayer);
}

void Lobby_Sandbox::leaveLobby()
{
	clear();
}

void Lobby_Sandbox::update(double dt)
{
	switch (m_lobbyState)
	{
	case Setup: {
		if (m_lobby.isPlayersReady()) {
			m_lobbyState = LobbyState::Countdown;
			m_countdownTimer = m_countdownDuration;
		}
	} break;
	case Countdown: {
		if (m_lobby.isPlayersReady()) {
			m_countdownTimer -= (float)dt;
			if (m_countdownTimer <= 0.f) {
				// Update seed for next match
				srand((unsigned int)time(NULL));
				m_lobby.m_lobbySettings.seed = rand();
				startMatch();
			}
		}
		else {
			// abort countdown
			m_lobbyState = LobbyState::Setup;
			m_countdownTimer = m_countdownDuration;
		}
	} break;
	case Connecting: {

	} break;
	case InGame: {
		
	} break;
	}
}

void Lobby_Sandbox::requestTeam(int teamIndex)
{
	LobbyPlayerInfo* player = m_lobby.getLobbyPlayer(getSteamId());
	if (player) {
		std::vector<LobbyPlayerInfo> players = m_lobby.getAllPlayers();
		int teamMemberCount = 0;
		for (const LobbyPlayerInfo& player : players)
			teamMemberCount += (player.m_teamIndex == teamIndex);
		GameModeInfo gameModeInfo = GAME_MODE_INFO[(int)m_lobby.m_lobbySettings.gamemode];
		int playersPerTeam = gameModeInfo.playerCapacity / gameModeInfo.teamCapacity;
		if (teamMemberCount < playersPerTeam) // if team not full
			player->m_teamIndex = teamIndex;
	}
}

void Lobby_Sandbox::requestColor(TeamVariables::ColorType color)
{
	bool isTeams = m_lobby.m_lobbySettings.isTeams(); // may only request colors if free for all
	if (!isTeams) {
		LobbyPlayerInfo* player = m_lobby.getLobbyPlayer(getSteamId());
		if (player) {
			m_lobby.giveColorToTeam(player->m_teamIndex, color);
		}
	}
}

void Lobby_Sandbox::requestReadyState(bool readyState)
{
	LobbyPlayerInfo* player = m_lobby.getLobbyPlayer(getSteamId());
	if (player)
		player->m_readyState = readyState;
}

void Lobby_Sandbox::requestBot()
{
	std::wstring botName = m_lobby.getRandomBotName();
	int botTeam;
	TeamVariables::ColorType botColor;
	if (m_lobby.getTeamForNewPlayer(botTeam, botColor))
		m_lobby.addBot(botName, botTeam, botColor);
}

void Lobby_Sandbox::requestSettings(const LobbySettings& settings)
{
	if (m_activeLobbyCreationInfo.isLockedSettings)
		return; // cannot change locked settings

	const bool updateGameMode = m_lobby.m_lobbySettings.gamemode != settings.gamemode;
	m_lobby.m_lobbySettings = settings;
	if (updateGameMode) {
		m_lobby.setupLobbyTeams();
		fixPlayerTeams();
	}
}

void Lobby_Sandbox::requestKickPlayer(CSteamID steamId)
{
	// sandbox has no other players and you cannot kick yourself.
}

void Lobby_Sandbox::requestKickBot(std::wstring botName)
{
	m_lobby.removeBot(botName);
	fixPlayerTeams();
}

Lobby_Sandbox::Lobby_Sandbox()
{
	EventListener::attach<GameOverEvent>();
}

void Lobby_Sandbox::clear()
{
	m_lobby.clear();
	m_lobbyState = LobbyState::Setup;
	m_lobbyCreated = false;
	m_countdownTimer = m_countdownDuration;
	m_activeLobbyCreationInfo = LobbyCreationInfo();
}

void Lobby_Sandbox::startMatch()
{
	m_lobbyState = LobbyState::InGame;

	Network::getInstance()->networkInitiate();
	StartGameEvent event;
	event.dispatch();
}

void Lobby_Sandbox::fixPlayerTeams()
{
	GameModeInfo gameModeInfo = GAME_MODE_INFO[(int)m_lobby.m_lobbySettings.gamemode];
	int overflowCount = (int)m_lobby.getAllPlayers().size() - (int)gameModeInfo.playerCapacity;
	if (overflowCount > 0) { // if too many players in new gamemode
		// Remove overflowing bots
		for (size_t i = 0; i < overflowCount; i++) {
			if (!m_lobby.m_botPlayers.empty())
				m_lobby.m_botPlayers.pop_back();
		}
	}

	// Readd all players
	std::vector<LobbyPlayerInfo> players = m_lobby.getAllPlayers(); // copy players
	m_lobby.m_lobbyPlayers.clear();
	m_lobby.m_botPlayers.clear();
	for (auto& player : players) {
		m_lobby.getTeamForNewPlayer(player.m_teamIndex, player.m_playerColor);
		m_lobby.addPlayer(player);
	}
}

void Lobby_Sandbox::onEvent(const Event* e)
{
	if (!isInLobby())
		return; // only handle event if lobby is active.

	EventID id = e->getID();
	if (GameOverEvent::getEventID() == id)
	{
		// reset ready state
		for (LobbyPlayerInfo& player : m_lobby.m_lobbyPlayers)
			player.m_readyState = false;
		// reset state
		m_lobbyState = LobbyState::Setup;
	}
}

std::string Lobby_Sandbox::getLobbyName() const
{
	return wstr2str(m_activeLobbyCreationInfo.name);
}

LobbyState Lobby_Sandbox::getLobbyState() const
{
	return m_lobbyState;
}

const LobbySettings& Lobby_Sandbox::getLobbySettings() const
{
	return m_lobby.m_lobbySettings;
}

bool Lobby_Sandbox::isSettingsLocked() const
{
	return m_activeLobbyCreationInfo.isLockedSettings;
}

bool Lobby_Sandbox::isCountdownActive() const
{
	return m_lobbyState == LobbyState::Countdown;
}

size_t Lobby_Sandbox::getCountdown() const
{
	return (size_t)ceil(max(m_countdownTimer, 0.f));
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
	return m_lobby.getAllPlayers();
}

LobbyPlayerInfo* Lobby_Sandbox::getLobbyPlayer(CSteamID steamId)
{
	return m_lobby.getLobbyPlayer(steamId);
}

std::vector<LobbyTeamInfo> Lobby_Sandbox::getLobbyTeams() const
{
	return m_lobby.m_lobbyTeams;
}
