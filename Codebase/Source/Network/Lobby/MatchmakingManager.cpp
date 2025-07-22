#include "pch.h"
#include "LobbyManager.h"
#include "MatchmakingManager.h"
#include "GameplayEvents.h"

void MatchmakingManager::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (StartGameEvent::getEventID() == id) {
		if (m_state == MatchmakingState::WaitingForMatch) {
			if (m_enableDebugging)
				LOG_MESSAGE("Matchmaking: Starting Game!");
			m_receivedStartMatchEvent = true;
		}
	}
}

GameModeType MatchmakingManager::pickRandomGamemodeFromFilter(const MatchmakingFilterSettings& filter) const
{
	std::vector<GameModeType> gamemodes;
	for (size_t i = 0; i < (size_t)GameModeType::LENGTH; i++)
	{
		if (filter.m_gamemodeFilter.test(i))
			gamemodes.push_back((GameModeType)i);
	}
	if (gamemodes.empty())
		return GameModeType::None;
	else
		return gamemodes[rand() % gamemodes.size()];
}

std::string MatchmakingManager::toReadableTime(int seconds)
{
	int hours = seconds / 3600;
	int minutes = (seconds % 3600) / 60;
	int secs = seconds % 60;
	std::string result;
	if (hours > 0)
		result += std::to_string(hours) + "h ";
	if (minutes > 0)
		result += std::to_string(minutes) + "m ";
	if (secs > 0)
		result += std::to_string(secs) + "s";
	if (result.empty())
		result = "0s";
	if (result.back() == ' ')
		result.pop_back(); // remove trailing space
	return result;
}

void MatchmakingManager::reset()
{
	m_lobbyId = k_steamIDNil; // reset lobby id
	m_state = MatchmakingState::Idle; // reset state
	m_lobbyBlacklist.clear();
	m_matchmakingDuration = 0.f; // reset matchmaking duration
	m_autoRequeueTimer = 0.f;
	m_receivedStartMatchEvent = false;
}

void MatchmakingManager::setAutoRequeue(bool autoRequeue)
{
	m_autoRequeueEnabled = autoRequeue;
}

bool MatchmakingManager::getAutoRequeue() const
{
	return m_autoRequeueEnabled;
}

void MatchmakingManager::setFilterSettings(const MatchmakingFilterSettings& filter)
{
	bool isValid = filter.m_gamemodeFilter.any() && !filter.m_gamemodeFilter.test((size_t)GameModeType::None);
	if (isValid)
		m_filterSettings = filter;
}

void MatchmakingManager::startMatchmaking()
{
	if (m_state == MatchmakingState::Idle) {
		if (!m_lobbyListManager.isSearchingForLobbies()) {
			m_lobbyListManager.addQuickmatchSearchFilters(m_filterSettings);
			m_lobbyListManager.findLobbies();
			m_state = MatchmakingState::Searching;
			if (m_enableDebugging)
				LOG_MESSAGE("Matchmaking: Searching for lobby!");
		}
		else {
			LOG_WARNING("Already searching for lobbies!");
		}
	}
	else {
		LOG_WARNING("Matchmaking already started!");
	}
}

void MatchmakingManager::stopMatchmaking()
{
	LobbyManager& lobbyMan = *m_lobbyManager;
	lobbyMan.leaveMatchLobby();
	this->reset();
}

void MatchmakingManager::update(double dt)
{
	LobbyManager& lobbyMan = *m_lobbyManager;
	switch (m_state)
	{
	case MatchmakingState::Idle: {
		m_matchmakingFeedback = "";
		break;
	}
	case MatchmakingState::Searching: {
		const bool finishedSearchingForLobbies = !m_lobbyListManager.isSearchingForLobbies();
		if (finishedSearchingForLobbies) {
			const LobbyGroupInfo groupInfo = m_lobbyManager->getGroupInfo();
			const int slotsAvailable = (groupInfo.isInGroup ? groupInfo.members.size() : 1);
			m_lobbyListManager.addFilter_slotsAvailable(slotsAvailable);
			const std::vector<LobbyInfo>& lobbies = m_lobbyListManager.getLobbies();
			if (m_enableDebugging) {
				LOG_MESSAGE("Matchmaking: Logging found lobbies:");
				for (const LobbyInfo& info : lobbies) {
					std::string logInfo = " - SteamID: " + std::to_string(info.gameServer.ConvertToUint64());
					if (std::find(m_lobbyBlacklist.begin(), m_lobbyBlacklist.end(), info.gameServer) != m_lobbyBlacklist.end())
						logInfo += " (blacklisted)";
					LOG_MESSAGE(logInfo);
				}
				if (lobbies.empty())
					LOG_MESSAGE(" - No lobbies found!");
			}
			// Try to connect to lobby
			// find best, non blacklisted lobby
			m_lobbyId = k_steamIDNil; // reset lobby id
			const LobbyInfo* lobbyInfo = nullptr; // lobby info to connect to
			for (const LobbyInfo& info : lobbies) {
				const CLobbyID lobbyId = info.gameServer;
				if (std::find(m_lobbyBlacklist.begin(), m_lobbyBlacklist.end(), lobbyId) != m_lobbyBlacklist.end())
					continue; // skip blacklisted lobby
				lobbyInfo = &info;
				break;
			}
			if (lobbyInfo) {
				m_lobbyId = lobbyInfo->gameServer;
				lobbyMan.joinMatchLobby(m_lobbyId);
				m_state = MatchmakingState::ConnectingToLobby;
				if (m_enableDebugging)
					LOG_MESSAGE("Matchmaking: Connecting to lobby!");
			}
			else {
				// Note: Maybe try and search for new lobbies again? (with other filter settings)
				// didnt find lobby
				// create a new lobby
				LobbyCreationInfo lobbyCreationInfo;
				lobbyCreationInfo.name = L"Quickplay";
				lobbyCreationInfo.isCustom = false;
				lobbyCreationInfo.isPrivate = false;
				lobbyCreationInfo.gamemode = pickRandomGamemodeFromFilter(m_filterSettings);
				lobbyMan.createMatchLobby(lobbyCreationInfo);
				m_state = MatchmakingState::ConnectingToLobby;
				if (m_enableDebugging)
					LOG_MESSAGE("Matchmaking: Didnt find lobby, creating lobby!");
			}
		}
		else {
			m_matchmakingFeedback = "Searching for lobbies";
		}
		break;
	}
	case MatchmakingState::ConnectingToLobby: {
		m_matchmakingFeedback = "Connecting to lobby";
		const bool finishedConnectingToLobby = lobbyMan.isConnectedToMatchLobby() && lobbyMan.getMatchLobbyStatus() == LobbyStatus::Healthy;
		if (finishedConnectingToLobby) {
			m_waitingForPlayersTimer = 0;
			m_state = MatchmakingState::WaitingForPlayers; // go to waiting for players
		}
		else if (lobbyMan.getMatchLobbyStatus() == LobbyStatus::Broken) {
			// failed to connect to lobby
			lobbyMan.leaveMatchLobby(); // leave lobby
			m_lobbyBlacklist.push_back(m_lobbyId); // blacklist lobby
			m_lobbyId = k_steamIDNil; // reset lobby id
			m_state = MatchmakingState::Searching; // go back to searching
			if (m_enableDebugging)
				LOG_MESSAGE("Matchmaking: invalid lobby, going back to searching!");
		}
		break;
	}
	case MatchmakingState::WaitingForPlayers: {
		bool validLobby = lobbyMan.isConnectedToMatchLobby() && lobbyMan.getMatchLobbyStatus() == LobbyStatus::Healthy;
		if (!validLobby) {
			lobbyMan.leaveMatchLobby();
			m_lobbyBlacklist.push_back(m_lobbyId); // blacklist lobby
			m_lobbyId = k_steamIDNil; // reset lobby id
			m_state = MatchmakingState::Searching; // go back to searching
			if (m_enableDebugging)
				LOG_MESSAGE("Matchmaking: invalid lobby, going back to searching!");
		}
		else {
			const std::vector<LobbyPlayerInfo> players = lobbyMan.getLobby().getLobbyPlayers();
			int nrOfRealPlayers = 0;
			std::for_each(players.begin(), players.end(), [&nrOfRealPlayers](const LobbyPlayerInfo& player) { nrOfRealPlayers += player.m_isBot ? 0 : 1; });
			const LobbySettings& settings = lobbyMan.getLobby().getLobbySettings();
			const GameModeInfo& gamemodeInfo = GAME_MODE_INFO[(int)settings.gamemode];
			if (lobbyMan.getLobby().isLobbyOwner()) {
				// check if lobby is full
				if (players.size() >= gamemodeInfo.playerCapacity) {
					// lobby is full, start game
					lobbyMan.getLobby().requestTimeLimit((size_t)m_lobbyTimeLimit);
					m_state = MatchmakingState::WaitingForMatch; // go to waiting for match
					if (m_enableDebugging)
						LOG_MESSAGE("Matchmaking: Lobby became full, start match!");
				}
				// update waiting timer
				// start match if timer is up and has more than 1 connected players
				// - fill empty slots with bots
				m_waitingForPlayersTimer += (float)dt;
				if (m_waitingForPlayersTimer >= m_waitingForPlayersTimerTimeout && nrOfRealPlayers >= 2) {
					// fill empty slots with bots
					const int botsToAdd = (int)gamemodeInfo.playerCapacity - nrOfRealPlayers;
					for (size_t i = 0; i < botsToAdd; i++)
						lobbyMan.getLobby().requestBot();
					// force start game
					lobbyMan.getLobby().requestTimeLimit((size_t)m_lobbyTimeLimit);
					m_state = MatchmakingState::WaitingForMatch; // go to waiting for match
					if (m_enableDebugging)
						LOG_MESSAGE("Matchmaking: Lobby timed out, starting match with bots!");
				}
			}
			else { // is not lobby owner
				if (lobbyMan.getLobby().getLobbyState() == LobbyState::Connecting) { // in case match start before lobby is full
					m_state = MatchmakingState::WaitingForMatch; // go to waiting for match
					if (m_enableDebugging)
						LOG_MESSAGE("Matchmaking: Connecting to match!");
				}
				else if (players.size() >= gamemodeInfo.playerCapacity) { // if lobby is full
					// lobby is full, wait for match
					m_state = MatchmakingState::WaitingForMatch; // go to waiting for match
					if (m_enableDebugging)
						LOG_MESSAGE("Matchmaking: Lobby became full, start match!");
				}
			}

			m_matchmakingFeedback = std::string("Waiting for players (") + std::to_string(nrOfRealPlayers) + "/" + std::to_string(gamemodeInfo.playerCapacity) + ")";
		}
		break;
	}
	case MatchmakingState::WaitingForMatch: {
		if (m_receivedStartMatchEvent) {
			m_receivedStartMatchEvent = false;
			reset(); // reset matchmaking (but dont leave match lobby)
			if (m_autoRequeueEnabled) {
				m_autoRequeueTimer = 0.f; // reset timer
				m_state = MatchmakingState::AutoRequeue; // go to auto requeue
			}
		}
		else {
			bool validLobby = lobbyMan.isConnectedToMatchLobby() && lobbyMan.getMatchLobbyStatus() == LobbyStatus::Healthy;
			if (!validLobby) {
				lobbyMan.leaveMatchLobby();
				m_lobbyBlacklist.push_back(m_lobbyId); // blacklist lobby
				m_lobbyId = k_steamIDNil; // reset lobby id
				m_state = MatchmakingState::Searching; // go back to searching
				if (m_enableDebugging)
					LOG_MESSAGE("Matchmaking: invalid lobby, going back to searching!");
			}
			else {
				m_matchmakingFeedback = "Starting Match";
			}
		}
		break;
	}
	case MatchmakingState::AutoRequeue: {
		m_autoRequeueTimer += (float)dt;
		if (m_autoRequeueTimer >= m_autoRequeueWaitTime) {
			m_autoRequeueTimer = 0.f;
			if (m_enableDebugging)
				LOG_MESSAGE("Matchmaking: Auto requeuing!");
			stopMatchmaking();
			startMatchmaking();
		}
		const float remainingTime = m_autoRequeueWaitTime - m_autoRequeueTimer;
		const int remainingSeconds = (int)floor(remainingTime);
		m_matchmakingFeedback = "Requeuing in " + toReadableTime(remainingSeconds);
		break;
	}
	}
	if (m_state != MatchmakingState::Idle) {
		m_matchmakingDuration += (float)dt;
	}
}

MatchmakingState MatchmakingManager::getState() const
{
	return m_state;
}

std::string MatchmakingManager::getMatchmakingFeedback() const
{
	return m_matchmakingFeedback;
}

float MatchmakingManager::getMatchmakingDuration() const
{
	return m_matchmakingDuration;
}

MatchmakingManager::MatchmakingManager(LobbyManager* pLobbyManager) : m_lobbyManager(pLobbyManager)
{
	EventListener::attach<StartGameEvent>();
}

MatchmakingManager::~MatchmakingManager()
{
	if (m_state != MatchmakingState::Idle)
		stopMatchmaking();
}
