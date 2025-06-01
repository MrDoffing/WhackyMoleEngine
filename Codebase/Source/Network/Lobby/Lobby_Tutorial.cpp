#include "pch.h"
#include "Lobby_Tutorial.h"
#include "Network.h"
#include "GameplayEvents.h"
#include "UIEvents.h"
#include "Controls.h"

void Lobby_Tutorial::createLobby(const LobbyCreationInfo& lobbyCreationInfo)
{
	m_lobbyCreated = true;
	m_activeLobbyCreationInfo = lobbyCreationInfo;

	/*static int seed = 0;
	seed++;*/

	// Setup settings
	LobbySettings settings;
	settings.lockedSettings = !lobbyCreationInfo.isCustom;
	settings.gamemode = lobbyCreationInfo.gamemode;
	settings.playerCapacity = lobbyCreationInfo.playerCapacity;
	settings.mapsize = 8;
	settings.mineralDensity = 8;
	settings.seed = 4;
	settings.powerUpFrequency = 0;
	settings.hotSpotFrequency = 0;
	settings.wormCount = 0;
	settings.numberOfCarts = 1;
	settings.gameTime = 60;
	settings.pointsGoal = 20;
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

void Lobby_Tutorial::leaveLobby()
{
	clear();
}

void Lobby_Tutorial::update(double dt)
{
	switch (m_lobbyState)
	{
	case Setup: {
		startMatch();
		
	} break;
	case Countdown: {
		
	} break;
	case Connecting: {

	} break;
	case InGame: {
		/*if (Controls::controlPressed(Controls::INTERACT))
			std::cout << "Seed: " << std::to_string(m_lobby.m_lobbySettings.seed) << "\n";*/
	} break;
	}
}

void Lobby_Tutorial::requestTeam(int teamIndex)
{
}

void Lobby_Tutorial::requestColor(TeamVariables::ColorType color)
{
	bool isTeams = m_lobby.m_lobbySettings.isTeams(); // may only request colors if free for all
	if (!isTeams) {
		LobbyPlayerInfo* player = m_lobby.getLobbyPlayer(getSteamId());
		if (player) {
			m_lobby.giveColorToTeam(player->m_teamIndex, color);
		}
	}
}

void Lobby_Tutorial::requestReadyState(bool readyState)
{
}

void Lobby_Tutorial::requestBot()
{
}

void Lobby_Tutorial::requestSettings(const LobbySettings& settings)
{
}

Lobby_Tutorial::Lobby_Tutorial()
{
	EventListener::attach<GameOverEvent>();
}

void Lobby_Tutorial::clear()
{
	m_lobby.clear();
	m_lobbyState = LobbyState::Setup;
	m_lobbyCreated = false;
	m_activeLobbyCreationInfo = LobbyCreationInfo();
}

void Lobby_Tutorial::startMatch()
{
	m_lobbyState = LobbyState::InGame;

	Network::getInstance()->networkInitiate();
	StartGameEvent event;
	event.dispatch();
}

void Lobby_Tutorial::fixPlayerTeams()
{
}

void Lobby_Tutorial::onEvent(const Event* e)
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

std::string Lobby_Tutorial::getLobbyName() const
{
	return wstr2str(m_activeLobbyCreationInfo.name);
}

CLobbyID Lobby_Tutorial::getLobbyId() const
{
	return k_steamIDNil; // tutorial lobby has no id
}

LobbyState Lobby_Tutorial::getLobbyState() const
{
	return m_lobbyState;
}

const LobbySettings& Lobby_Tutorial::getLobbySettings() const
{
	return m_lobby.m_lobbySettings;
}

CSteamID Lobby_Tutorial::getLobbyOwner() const
{
	return getSteamId();
}

bool Lobby_Tutorial::isLobbyOwner() const
{
	return true;
}

bool Lobby_Tutorial::isInLobby() const
{
	return m_lobbyCreated;
}

std::vector<LobbyPlayerInfo> Lobby_Tutorial::getLobbyPlayers() const
{
	return m_lobby.getAllPlayers();
}

LobbyPlayerInfo* Lobby_Tutorial::getLobbyPlayer(CSteamID steamId)
{
	return m_lobby.getLobbyPlayer(steamId);
}

std::vector<LobbyTeamInfo> Lobby_Tutorial::getLobbyTeams() const
{
	return m_lobby.m_lobbyTeams;
}