#include "pch.h"
#include "MatchState.h"
#include "UIEvents.h"
#include "Scene.h"
#include "PlayerState.h"
#include "MineralPlacer.h"
#include <unordered_map>

void MatchState::generateHotspot()
{
	if (!SceneItem::isLinked())
		return;

	MineralHotspot* hotspotObj = MineralPlacer::placeHotspot(*getScene());
}

void MatchState::generatePowerupBox()
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	// Find position in cave
	float3 pos;
	float3 dir = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
	dir.Normalize();
	float3 scale = scene.m_mc->getScale();
	do
	{
		pos = RandomFloat3(0.f, 1.f) * scale;
	} while (scene.m_mc->isInGround(pos));

	float dist = 10;
	float3 intersectPosition, intersectNormal;
	float3 rayDir = float3(RandomFloat(-1.f, 1.f), -0.5, RandomFloat(-1.f, 1.f));

	if (scene.m_mc->raycast(pos, rayDir, dist, intersectPosition, intersectNormal)) {
		pos = intersectPosition;
		dir = intersectNormal;
	}

	Transformation transform;
	transform.setPosition(pos);
	transform.lookTo(dir);	// Set rotation based on terrain normal
	transform.rotateByAxis(dir, RandomFloat(0.f, (float)M_PI * 2));	// Rotate along normal

	std::shared_ptr<GameObject> obj = scene.createNetworkGameObject(Scene::NetworkClass::NOT_PowerupBox, transform.getPosition(), transform.getRotation(), transform.getScale());
	PowerupBox* box = static_cast<PowerupBox*>(obj.get());
	PowerupBox::InitParams params;
	params.type = (PowerupType)(rand() % PowerupType::LENGTH); // Random powerup type
	box->init(params);
}

void MatchState::handleMatchTimer(float dt)
{
	// Update timer
	m_matchTimer = max(m_matchTimer - dt, 0.f);
	// Inform UI
	GameTimeEvent event;
	event.timeLeft = m_matchTimer;
	event.dispatch();
}

void MatchState::handleGameOver(float dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	// Match is done either when:
		// * Timer reaches zero.
		// * A player has deposited minerals equal or greater than goal.
	bool gameFinished = false;

	// Evaluate timer
	if (m_matchTimer <= 0.f) {
		gameFinished = true;
	}

	// Evaluate Players
	const std::vector<std::shared_ptr<PlayerState>>* playerStates = scene.getGameObjects<PlayerState>();
	if (playerStates) {
		if (m_lobbySettings.isTeams()) {
			std::unordered_map<int, int> teamBankTotals;
			for (auto& playerState : *playerStates) {
				int teamIndex = playerState->getData().teamIndex;
				if (teamIndex < 0)
					continue;
				teamBankTotals[teamIndex] += playerState->getBankScore();
			}

			for (const auto& teamTotal : teamBankTotals) {
				if (teamTotal.second >= m_lobbySettings.pointsGoal) {
					gameFinished = true;
					break;
				}
			}
		}
		else {
			for (auto& playerState : *playerStates)
			{
				if (playerState->getBankScore() >= m_lobbySettings.pointsGoal) {
					gameFinished = true;
					break;
				}
			}
		}
	}

	if (gameFinished) {
		onMatchEnd();
	}
}

void MatchState::handleHotspots(float dt)
{
	float gameTimeLeft = m_matchTimer;
	float gameTimeSetting = m_lobbySettings.gameTime * 60.f;
	int spawnInterval = m_lobbySettings.hotSpotFrequency;

	if (gameTimeLeft != gameTimeSetting && gameTimeLeft > 0.f && spawnInterval != 0)
	{
		float timeInMatch = gameTimeSetting - gameTimeLeft;
		//timeInMatch -= 120.f; //No hotspots during first two minutes
		int expectedHotspots = (int)std::floor(timeInMatch / spawnInterval);
		if (expectedHotspots > m_hotspotSpawned)
		{
			m_hotspotSpawned++;
			generateHotspot();
		}
	}
}

void MatchState::handlePowerups(float dt)
{
	float gameTimeLeft = m_matchTimer;
	float gameTimeSetting = m_lobbySettings.gameTime * 60.f;
	int spawnInterval = m_lobbySettings.powerUpFrequency;

	if (gameTimeLeft != gameTimeSetting && gameTimeLeft > 0.f && spawnInterval != 0)
	{
		float timeInMatch = gameTimeSetting - gameTimeLeft;
		int expectedPowerupBoxes = (int)std::floor(timeInMatch / spawnInterval);
		if (expectedPowerupBoxes > m_powerupBoxesSpawned)
		{
			m_powerupBoxesSpawned++;
			generatePowerupBox();
		}
	}
}

void MatchState::onMatchStart()
{
	if (m_matchStateType != MatchStateType::Playing) {
		m_matchStateType = MatchStateType::Playing;

	}
}

void MatchState::onMatchEnd()
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	if (m_matchStateType != MatchStateType::Ended) {
		m_matchStateType = MatchStateType::Ended;

		// store so that PostMatchScoreState may use.
		Network::PostMatchScoreboard& postMatchScoreboard = Network::getInstance()->m_postMatchScoreboard;
		std::map<size_t, LobbyTeamInfo> teamInfoMap;
		for (size_t i = 0; i < m_teamsInfo.size(); i++)
			teamInfoMap[i] = m_teamsInfo[i];
		postMatchScoreboard.m_teamsInfo = teamInfoMap;
		postMatchScoreboard.m_settings = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings();
		postMatchScoreboard.m_scoreboard.playerEntries = getScoreboardEntries(scene);
		postMatchScoreboard.m_scoreboard.teamEntries = getScoreboardTeamEntries(scene);

		GameOverEvent e;
		e.dispatch();

		if (isHost()) {
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::MatchEnd, NetworkMessageDestination::Clients);
			msg.send();
		}
	}
}

void MatchState::_update(float dt)
{
	if (m_isInitialized) {
		if (m_matchStateType == MatchStateType::Playing) {
			handleMatchTimer(dt);

			if (isHost()) {
				handleGameOver(dt);
				handleHotspots(dt);
				handlePowerups(dt);
			}
		}
	}
}

void MatchState::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	switch (msgType)
	{
	case Message::Init: {
		LobbySettings settings;
		std::vector<LobbyTeamInfo> teamsInfo;
		message >> settings;
		message >> teamsInfo;
		init(settings, teamsInfo);
		break;
	}
	case Message::MatchStart:
		onMatchStart();
		break;
	case Message::MatchEnd:
		onMatchEnd();
		break;
	}
}

void MatchState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (StartMatchEvent::getEventID() == id)
	{
		if (isHost()) { // only host shall listen to this (no guarantee for remote object to spawn before event is triggered)
			const StartMatchEvent* v = static_cast<const StartMatchEvent*>(e);
			onMatchStart();
			{
				ObjectMessage msg = createInternalMessage(Message::MatchStart, NetworkMessageDestination::Clients);
				msg.send();
			}
		}
	}
}

DirectX::BoundingBox MatchState::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MatchState::onInitilization()
{
}

void MatchState::init(const LobbySettings& lobbySettings, std::vector<LobbyTeamInfo> teamsInfo)
{
	m_isInitialized = true;
	m_lobbySettings = lobbySettings;
	m_teamsInfo = teamsInfo;

	m_matchTimer = (float)lobbySettings.gameTime * 60.f; // gameTime is stored as minutes

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Init, NetworkMessageDestination::Clients);
		msg << lobbySettings;
		msg << teamsInfo;
		msg.send();
	}
}

std::vector<ServerToClient::ScoreboardEntry> MatchState::getScoreboardEntries(Scene& scene)
{
	std::vector<ServerToClient::ScoreboardEntry> entries;
	const std::vector<std::shared_ptr<PlayerState>>* playerStates = scene.getGameObjects<PlayerState>();
	if (playerStates) {
		entries.reserve(playerStates->size());
		for (const auto& playerState : *playerStates)
			entries.push_back(playerState->getScoreboardEntry());
		std::qsort(entries.data(), entries.size(), sizeof(*entries.data()), [](const void* a, const void* b) {
			const ServerToClient::ScoreboardEntry* aEntry = static_cast<const ServerToClient::ScoreboardEntry*>(a);
			const ServerToClient::ScoreboardEntry* bEntry = static_cast<const ServerToClient::ScoreboardEntry*>(b);
			if (aEntry->bankedScore != bEntry->bankedScore)
				return bEntry->bankedScore - aEntry->bankedScore;
			else if (aEntry->inventoryScore != bEntry->inventoryScore)
				return bEntry->inventoryScore - aEntry->inventoryScore;
			else if (aEntry->kills != bEntry->kills)
				return bEntry->kills - aEntry->kills;
			else if (aEntry->deaths != bEntry->deaths)
				return bEntry->deaths - aEntry->deaths;
			else
				return 0;
			});
	}

	return entries;
}

std::vector<ServerToClient::ScoreboardTeamEntry> MatchState::getScoreboardTeamEntries(Scene& scene)
{
	std::vector<ServerToClient::ScoreboardTeamEntry> entries;
	const std::vector<std::shared_ptr<PlayerState>>* playerStates = scene.getGameObjects<PlayerState>();
	if (playerStates) {
		for (const auto& playerState : *playerStates)
		{
			ServerToClient::ScoreboardEntry playerEntry = playerState->getScoreboardEntry();
			auto iterEntry = std::find_if(entries.begin(), entries.end(), [&playerEntry](const auto& entry) { return entry.teamIndex == playerEntry.teamIndex; });
			if (iterEntry == entries.end()) {
				entries.push_back(ServerToClient::ScoreboardTeamEntry(playerEntry.teamIndex));
				iterEntry = entries.end() - 1;
			}
			iterEntry->bankedScore += playerEntry.bankedScore;
			iterEntry->inventoryScore += playerEntry.inventoryScore;
			iterEntry->kills += playerEntry.kills;
			iterEntry->deaths += playerEntry.deaths;

		}
		std::qsort(entries.data(), entries.size(), sizeof(*entries.data()), [](const void* a, const void* b) {
			const ServerToClient::ScoreboardTeamEntry* aEntry = static_cast<const ServerToClient::ScoreboardTeamEntry*>(a);
			const ServerToClient::ScoreboardTeamEntry* bEntry = static_cast<const ServerToClient::ScoreboardTeamEntry*>(b);
			if (aEntry->bankedScore != bEntry->bankedScore)
				return bEntry->bankedScore - aEntry->bankedScore;
			else if (aEntry->inventoryScore != bEntry->inventoryScore)
				return bEntry->inventoryScore - aEntry->inventoryScore;
			else if (aEntry->kills != bEntry->kills)
				return bEntry->kills - aEntry->kills;
			else if (aEntry->deaths != bEntry->deaths)
				return bEntry->deaths - aEntry->deaths;
			else
				return 0;
			});
	}

	return entries;
}

void onStartMatchEvent2(const StartMatchEvent* event) {}

MatchState::MatchState() :
	GameObject(Identifier::GetClassID<MatchState>(), PhysicsType::None, false)
{
	EventListener::attach<StartMatchEvent>();
}
