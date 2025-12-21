#include "pch.h"
#include "Lobby_ChallengeMode.h"
#include "Network.h"
#include "GameplayEvents.h"
#include "UIEvents.h"
#include "Controls.h"

void Lobby_ChallengeMode::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	m_lobbyCreated = true;
	m_activeLobbyCreationInfo = lobbyCreationInfo;

	// Setup settings
	LobbySettings settings;
	settings.settingLocked = true;
	settings.gamemode = lobbyCreationInfo.gamemode;
	settings.mapsize = 20;
	settings.mineralDensity = 12;
	settings.seed = rand();
	settings.powerUpFrequency = 0;
	settings.hotSpotFrequency = 0;
	settings.wormCount = 4;
	settings.numberOfCarts = 2;
	settings.gameTime = 5;
	settings.pointsGoal = 99999;
	m_lobby.m_lobbySettings = settings;

	// Setup lobby teams
	m_lobby.initLobbyTeams();

	// Add local player
	m_lobby.addMember(this->getSteamId());
	m_lobby.getMember(this->getSteamId())->m_name = str2wstr(Network::getInstance()->getName());

	// fill lobby with bots
	const GameModeInfo gamemodeInfo = GAME_MODE_INFO[(int)lobbyCreationInfo.gamemode];
	const int nrOfBots = 4;
	for (size_t i = 0; i < nrOfBots; i++)
		m_lobby.addRandomBot();
}

void Lobby_ChallengeMode::leaveLobby()
{
	clear();
}

void Lobby_ChallengeMode::update(float dt)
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

void Lobby_ChallengeMode::requestColor(TeamVariables::ColorType color)
{
	bool isTeams = m_lobby.m_lobbySettings.isTeams(); // may only request colors if free for all
	if (!isTeams) {
		LobbyPlayerInfo player;
		if (m_lobby.getLobbyMember(getSteamId(), player)) {
			m_lobby.swapColorToTeam(player.m_teamIndex, color);
		}
	}
}

void Lobby_ChallengeMode::requestReadyState(bool readyState)
{
	LobbyBasic::PlayerInfo* player = m_lobby.getMember(getSteamId());
	if (player)
		player->m_readyState = readyState;
}

Lobby_ChallengeMode::Lobby_ChallengeMode()
{

}

void Lobby_ChallengeMode::clear()
{
	m_lobby.clear();
	m_lobbyState = LobbyState::Setup;
	m_lobbyCreated = false;
	m_activeLobbyCreationInfo = LobbyCreationInfo();
}

void Lobby_ChallengeMode::startMatch()
{
	m_lobbyState = LobbyState::InGame;

	Network::getInstance()->networkInitiate();
	StartGameEvent event;
	event.dispatch();
}

void Lobby_ChallengeMode::fixPlayerTeams()
{
}

void Lobby_ChallengeMode::onEvent(const Event* e)
{
	if (!isInLobby())
		return; // only handle event if lobby is active.

	EventID id = e->getID();
}

std::string Lobby_ChallengeMode::getLobbyName() const
{
	return wstr2str(m_activeLobbyCreationInfo.name);
}

LobbyState Lobby_ChallengeMode::getLobbyState() const
{
	return m_lobbyState;
}

const LobbySettings& Lobby_ChallengeMode::getLobbySettings() const
{
	return m_lobby.m_lobbySettings;
}

bool Lobby_ChallengeMode::isSettingsLocked() const
{
	return m_activeLobbyCreationInfo.isLockedSettings;
}

bool Lobby_ChallengeMode::isCountdownActive() const
{
	return m_lobbyState == LobbyState::Countdown;
}

size_t Lobby_ChallengeMode::getCountdown() const
{
	return (size_t)ceil(max(m_countdownTimer, 0.f));
}

CSteamID Lobby_ChallengeMode::getLobbyOwner() const
{
	return getSteamId();
}

bool Lobby_ChallengeMode::isLobbyOwner() const
{
	return true;
}

bool Lobby_ChallengeMode::isInLobby() const
{
	return m_lobbyCreated;
}

std::vector<LobbyPlayerInfo> Lobby_ChallengeMode::getLobbyPlayers() const
{
	return m_lobby.getLobbyPlayers();
}

bool Lobby_ChallengeMode::getLobbyPlayer(CSteamID steamId, LobbyPlayerInfo& player) const
{
	return m_lobby.getLobbyMember(steamId, player);
}

std::vector<LobbyTeamInfo> Lobby_ChallengeMode::getLobbyTeams() const
{
	return m_lobby.m_lobbyTeams;
}