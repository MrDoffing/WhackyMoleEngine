#include "pch.h"
#include "MatchMusicManager.h"
#include "NetworkUtility.h"
#include "GameplayEvents.h"
#include "UIEvents.h"
#include "Network.h"
#include "MatchState.h"

void MatchMusicManager::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (PlayerDamagedEvent::getEventID() == id)
	{
		const PlayerDamagedEvent* info = static_cast<const PlayerDamagedEvent*>(e);
		if (info->damage > 0.f) {
			NetShared::DamageType dmgType = (NetShared::DamageType)info->damageType;
			bool isDamagedByOtherPlayer = (info->targetId == Network::getInstance()->getClientId() &&
				info->sourceId != Network::getInstance()->getClientId() &&
				(dmgType == NetShared::DamageType::Dynamite || dmgType == NetShared::DamageType::Pickaxe));
			bool damagedOtherPlayer = (info->targetId != Network::getInstance()->getClientId() &&
				info->sourceId == Network::getInstance()->getClientId() &&
				(dmgType == NetShared::DamageType::Dynamite || dmgType == NetShared::DamageType::Pickaxe));
			if (isDamagedByOtherPlayer || damagedOtherPlayer) {
				requestTrack_withTimer(TrackType::Battle, 10.f);
			}
		}
	}
	else if (PlayerDeadEvent::getEventID() == id) {
		const PlayerDeadEvent* info = static_cast<const PlayerDeadEvent*>(e);
		if (info->dead && m_currentTrack != TrackType::Death) {
			for (size_t i = 0; i < (uint8_t)TrackType::LENGTH; i++)
				requestTrack((TrackType)i, false); // disable all requests
			requestTrack_withTimer(TrackType::Death, info->timer);
		}
	}
	else if (GameTimeEvent::getEventID() == id) {
		const GameTimeEvent* info = static_cast<const GameTimeEvent*>(e);
		float timeLeft = info->timeLeft;
		if (timeLeft < m_hurryTimeThreshold && Network::getInstance()->m_gameState == ClientGameState::inGame) {
			m_matchAlmostOver = true;
		}
	}
}

void MatchMusicManager::switchTrack(TrackType track)
{
	if (m_currentTrack != track) {
		// Switch track
		m_currentTrack = track;
	}
}

MatchMusicManager::Track& MatchMusicManager::getTrack(TrackType type)
{
	return m_tracks[(uint8_t)type];
}

bool MatchMusicManager::isAnyCloseToWinning() const
{
	if (!SceneItem::isLinked())
		return false;
	Scene& scene = *getScene();

	std::vector<ServerToClient::ScoreBoardEntry> scoreboardEntries = MatchState::getScoreBoardEntries(scene);

	const NetShared::LobbySettings& lobbySettings = Network::getInstance()->getLobbySettings();
	int pointsToWin = lobbySettings.pointsGoal;
	if (lobbySettings.teams) { // is teams
		struct TeamScore {
			float3 teamColor;
			int bankScore = 0;
			int inventoryScore = 0;
			TeamScore(float3 color) : teamColor(color) {}
		};
		std::vector<TeamScore> teamScores;
		// Create teams and accumulate scores
		for (size_t iPlayer = 0; iPlayer < scoreboardEntries.size(); iPlayer++)
		{
			const ServerToClient::ScoreBoardEntry& playerStat = scoreboardEntries[iPlayer];
			// find team
			int teamIdx = -1;
			for (size_t iTeam = 0; iTeam < teamScores.size(); iTeam++)
			{
				if (playerStat.color == teamScores[iTeam].teamColor) {
					teamIdx = (int)iTeam;
					break;
				}
			}
			if (teamIdx == -1) {
				// add team
				teamScores.push_back(TeamScore(playerStat.color));
				teamIdx = (int)teamScores.size() - 1;
			}
			// accumulate score to team
			TeamScore& team = teamScores[teamIdx];
			team.bankScore += playerStat.bankedScore;
			team.inventoryScore += playerStat.inventoryScore;
		}
		// check if any team is close to winning
		bool isAnyTeamCloseToWin = false;
		for (size_t iTeam = 0; iTeam < teamScores.size(); iTeam++) {
			isAnyTeamCloseToWin |= (teamScores[iTeam].bankScore + teamScores[iTeam].inventoryScore >= pointsToWin);
			if (isAnyTeamCloseToWin)
				break;
		}
		return isAnyTeamCloseToWin;
	}
	else { // is free for all
		// check if any player has enough in bank and inventory to win
		bool isPlayerCloseToWin = false;
		for (size_t i = 0; i < scoreboardEntries.size(); i++)
		{
			const ServerToClient::ScoreBoardEntry& playerStat = scoreboardEntries[i];
			int totalPoints = playerStat.bankedScore + playerStat.inventoryScore;
			if (totalPoints >= pointsToWin) {
				isPlayerCloseToWin = true;
				break;
			}
		}
		return isPlayerCloseToWin;
	}
}

DirectX::BoundingBox MatchMusicManager::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MatchMusicManager::switchTrackMode(TrackMode mode)
{
	if (m_currentTrackMode != mode) {
		m_currentTrackMode = mode;
	}
}

void MatchMusicManager::requestTrack(TrackType track, bool request)
{
	getTrack(track).requested = request;
	getTrack(track).timer = 0.f;
}

void MatchMusicManager::requestTrack_withTimer(TrackType track, float timer)
{
	getTrack(track).requested = true;
	getTrack(track).timed = true;
	getTrack(track).timer = timer;
}

void MatchMusicManager::_update(double dt)
{
	// handle track mode
	if (m_matchAlmostOver) {
		switchTrackMode(TrackMode::Hurry);
	}
	else {
		if (isAnyCloseToWinning())
			switchTrackMode(TrackMode::Hurry);
		else
			switchTrackMode(TrackMode::Main);
	}


	// update tracks
	for (size_t i = 0; i < m_tracks.size(); i++)
		m_tracks[i].update(dt);
	// force walking track to be requested
	requestTrack(TrackType::Walking, true);

	// update track switching
	bool isCurrentTrackRequested = getTrack(m_currentTrack).requested;
	for (int i = (int)m_tracks.size() - 1; i >= 0; i--) // backwards loop!
	{
		int currentTrackPriority = (int)m_currentTrack;
		int trackPriority = i;
		if (trackPriority <= currentTrackPriority && isCurrentTrackRequested)
			break; // cant change to track

		if (m_tracks[i].requested) {
			switchTrack((TrackType)i);
			break;
		}
	}

	// Transition volume
	for (size_t i = 0; i < m_tracks.size(); i++)
	{
		{ // Main Track
			float volumeChangeSign = ((i == (uint8_t)m_currentTrack && m_currentTrackMode == TrackMode::Main) ? 1.f : -1.f);
			float volume = m_tracks[i].mainTrack.getVolume();
			volume = Clamp<float>(volume + volumeChangeSign * ((float)dt / m_transitionTime), 0.f, 1.f);
			m_tracks[i].mainTrack.setVolume(volume);
		}
		{ // Hurry Track
			float volumeChangeSign = ((i == (uint8_t)m_currentTrack && m_currentTrackMode == TrackMode::Hurry) ? 1.f : -1.f);
			float volume = m_tracks[i].hurryTrack.getVolume();
			volume = Clamp<float>(volume + volumeChangeSign * ((float)dt / m_transitionTime), 0.f, 1.f);
			m_tracks[i].hurryTrack.setVolume(volume);
		}
	}
}

void MatchMusicManager::init()
{
	std::string mainTrackNames[(uint8_t)TrackType::LENGTH] = {
		"Main Walking Temp",
		"Main Larry Temp",
		"Main Battle Temp",
		"Main Death Temp"
	};
	std::string hurryTrackNames[(uint8_t)TrackType::LENGTH] = {
		"Hurry Walking Temp",
		"Hurry Larry Temp",
		"Hurry Battle Temp",
		"Hurry Death Temp"
	};
	// load tracks
	for (size_t i = 0; i < m_tracks.size(); i++) {
		m_tracks[i].mainTrack.setSound(mainTrackNames[i], SoundType::Music);
		m_tracks[i].mainTrack.setVolume(0.f);
		m_tracks[i].hurryTrack.setSound(hurryTrackNames[i], SoundType::Music);
		m_tracks[i].hurryTrack.setVolume(0.f);
	}
	// switch to default track
	switchTrack(TrackType::Walking);
	// play tracks simultainously
	for (size_t i = 0; i < m_tracks.size(); i++) {
		m_tracks[i].mainTrack.play(true);
		m_tracks[i].hurryTrack.play(true);
	}
}

MatchMusicManager::MatchMusicManager() : GameObject(Identifier::GetClassID<MatchMusicManager>(), PhysicsType::None)
{
	EventListener::attach<PlayerDamagedEvent>();
	EventListener::attach<PlayerDeadEvent>();
	EventListener::attach<GameTimeEvent>();
}

MatchMusicManager::~MatchMusicManager()
{
	for (size_t i = 0; i < m_tracks.size(); i++) {
		m_tracks[i].mainTrack.stop();
		m_tracks[i].hurryTrack.stop();
	}
}
