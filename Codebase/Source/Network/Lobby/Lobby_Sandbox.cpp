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
	m_lobby.initLobbyTeams();

	// Add local player
	LobbyBasic::PlayerInfo localPlayer = LobbyBasic::PlayerInfo(this->getSteamId());
	localPlayer.m_name = str2wstr(Network::getInstance()->getName());
	localPlayer.m_readyState = false;
	localPlayer.m_teamIndex = m_lobby.getTeamForNewPlayer();
	m_lobby.addMember(localPlayer);
}

void Lobby_Sandbox::leaveLobby()
{
	clear();
}

void Lobby_Sandbox::update(float dt)
{
	switch (m_lobbyState)
	{
	case Setup: {
		if (m_lobby.isMembersReady()) {
			m_lobbyState = LobbyState::Countdown;
			m_countdownTimer = m_countdownDuration;
		}
	} break;
	case Countdown: {
		if (m_lobby.isMembersReady()) {
			m_countdownTimer -= dt;
			if (m_countdownTimer <= -1.f) {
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
	m_lobby.setTeamForMember(getSteamId(), teamIndex);
}

void Lobby_Sandbox::requestColor(TeamVariables::ColorType color)
{
	bool isTeams = m_lobby.m_lobbySettings.isTeams(); // may only request colors if free for all
	if (!isTeams) {
		LobbyBasic::PlayerInfo* player = m_lobby.getMember(getSteamId());
		if (player) {
			m_lobby.swapColorToTeam(player->m_teamIndex, color);
		}
	}
}

void Lobby_Sandbox::requestReadyState(bool readyState)
{
	LobbyBasic::PlayerInfo* player = m_lobby.getMember(getSteamId());
	if (player)
		player->m_readyState = readyState;
}

void Lobby_Sandbox::requestBot()
{
	m_lobby.addRandomBot();
}

void Lobby_Sandbox::requestSettings(const LobbySettings& settings)
{
	if (m_activeLobbyCreationInfo.isLockedSettings)
		return; // cannot change locked settings

	bool unused;
	m_lobby.setLobbySettings(settings, unused);
}

void Lobby_Sandbox::requestKickPlayer(CSteamID steamId)
{
	// sandbox has no other players and you cannot kick yourself.
}

void Lobby_Sandbox::requestKickBot(std::wstring botName)
{
	m_lobby.removeBot(botName);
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

void Lobby_Sandbox::onEvent(const Event* e)
{
	if (!isInLobby())
		return; // only handle event if lobby is active.

	EventID id = e->getID();
	if (GameOverEvent::getEventID() == id)
	{
		// reset ready state
		m_lobby.resetReadyStates();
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
	return m_lobby.getLobbyPlayers();
}

bool Lobby_Sandbox::getLobbyPlayer(CSteamID steamId, LobbyPlayerInfo& player) const
{
	return m_lobby.getLobbyMember(steamId, player);
}

std::vector<LobbyTeamInfo> Lobby_Sandbox::getLobbyTeams() const
{
	return m_lobby.m_lobbyTeams;
}
