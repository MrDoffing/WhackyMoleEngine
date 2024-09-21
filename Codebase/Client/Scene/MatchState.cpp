#include "pch.h"
#include "MatchState.h"
#include "UIEvents.h"
#include "Scene.h"
#include "PlayerState.h"
#include "MineralPlacer.h"

void MatchState::generateHotspot()
{
	if (!SceneItem::isLinked())
		return;

	MineralHotspot* hotspotObj = MineralPlacer::placeHotspot(*getScene());
}

void MatchState::handleMatchTimer(double dt)
{
	// Update timer
	m_matchTimer = max(m_matchTimer - (float)dt, 0.f);
	// Inform UI
	GameTimeEvent event;
	event.timeLeft = m_matchTimer;
	event.dispatch();
}

void MatchState::handleGameOver(double dt)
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
		for (auto& playerState : *playerStates)
		{
			if (playerState->getBankScore() >= m_lobbySettings.pointsGoal) {
				gameFinished = true;
				break;
			}
		}
	}

	if (gameFinished) {
		GameOverEvent e;
		e.dispatch();
	}
}

void MatchState::handleHotspots(double dt)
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

void MatchState::_update(double dt)
{
	if (m_isInitialized && m_matchStarted) {

		handleMatchTimer(dt);

		if (isHost()) {
			handleGameOver(dt);
			handleHotspots(dt);
		}
	}
}

void MatchState::onInternalMessage(int type, DataStream& message)
{
	Message msgType = (Message)type;
	switch (msgType)
	{
	case Message::Init: {
		NetShared::LobbySettings settings;
		message >> settings;
		init(settings);
		break;
	}
	case Message::MatchStart:
		m_matchStarted = true;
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
			m_matchStarted = true;
			{
				ObjectMessage msg = createInternalMessage(Message::MatchStart, ClientToServer::Clients);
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

void MatchState::init(const NetShared::LobbySettings& lobbySettings)
{
	m_isInitialized = true;
	m_lobbySettings = lobbySettings;

	m_matchTimer = (float)lobbySettings.gameTime * 60.f; // gameTime is stored as minutes

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)Message::Init, ClientToServer::Clients);
		msg << lobbySettings;
		msg.send();
	}
}

void onStartMatchEvent2(const StartMatchEvent* event) {}

MatchState::MatchState() :
	GameObject(Identifier::GetClassID<MatchState>(), PhysicsType::None, false)
{
	EventListener::attach<StartMatchEvent>();
}
