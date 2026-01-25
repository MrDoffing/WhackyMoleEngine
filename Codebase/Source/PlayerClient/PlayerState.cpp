#include "pch.h"
#include "PlayerState.h"
#include "Network.h"
#include "Scene.h"
#include "EnemyPlayer.h"
#include "BotPlayer.h"
#include "MineralDrop.h"
#include "UIEvents.h"

DirectX::BoundingBox PlayerState::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void PlayerState::markForDeletion()
{
	GameObject::markForDeletion();

	// Remove linked player object
	if (m_isInitialized && m_playerObject)
		m_playerObject->markForDeletion();
}

void PlayerState::onInternalMessage(int type, DataStream& message)
{
	PlayerStateMessage msgType = static_cast<PlayerStateMessage>(type);
	switch (msgType)
	{
	case PlayerStateMessage::Initialize: {
		message >> m_data;
		m_isInitialized = true;
		setupEnemy(m_data);
		break;
	}
	case PlayerStateMessage::GiveBagScore: {
		int score;
		message >> score;
		giveBagScore(score);
		break;
	}
	case PlayerStateMessage::SetBagScore:
		int bag;
		message >> bag;
		setBag(bag);
		break;
	case PlayerStateMessage::SetBankScore:
		int bank;
		message >> bank;
		setBank(bank);
		break;
	case PlayerStateMessage::SetHealth:
		float health;
		message >> health;
		setHealth(health);
		break;
	case PlayerStateMessage::SetKills: {
		int kills;
		message >> kills;
		setKills(kills);
		break;
	}
	case PlayerStateMessage::Request_GiveBagScore: {
		int score;
		message >> score;
		giveBagScore(score);
		break;
	}
	case PlayerStateMessage::Request_GiveBankScore: {
		int score;
		message >> score;
		giveBankScore(score);
		break;
	}
	case PlayerStateMessage::Request_DealDamage: {
		float damage;
		ClientID sourceID;
		int damageType;
		float3 knockback;
		message >> damage >> sourceID >> damageType >> knockback;
		dealDamage(damage, sourceID, (NetShared::DamageType)damageType, knockback);
		break;
	}
	case PlayerStateMessage::Request_EarnKill: {
		earnKill();
		break;
	}
	case PlayerStateMessage::OnHealthChanged:
		float previousHealth;
		message >> previousHealth;
		onHealthChanged(previousHealth);
		break;
	case PlayerStateMessage::OnBagChanged:
		int previousBag;
		message >> previousBag;
		onBagChanged(previousBag);
		break;
	case PlayerStateMessage::OnBankChanged:
		int previousBank;
		message >> previousBank;
		onBankChanged(previousBank);
		break;
	case PlayerStateMessage::OnDeath:
		onDeath();
		break;
	case PlayerStateMessage::OnRespawn: {
		float3 position;
		message >> position;
		onRespawn(position);
		break;
	}
	case PlayerStateMessage::OnRegenerate:
		bool isStarting;
		message >> isStarting;
		onRegenerate(isStarting);
		break;
	case PlayerStateMessage::OnKnockback: {
		float3 knockback;
		message >> knockback;
		onKnockback(knockback);
		break;
	}
	case PlayerStateMessage::RenderHitmarker:
	{
		ClientID attackerId;
		int32_t weaponType;
		message >> attackerId >> weaponType;
		if (Network::getInstance()->getClientId() == attackerId)
		{
			RenderHitMarkerEvent hitmarkerEvent;
			hitmarkerEvent.weapontype = static_cast<NetShared::DamageType>(weaponType);
			hitmarkerEvent.dispatch();
		}
		break;
	}
	case PlayerStateMessage::AddKillfeed:
	{
		ClientID victim;
		ClientID killer;
		int damageType;
		message >> victim >> killer >> damageType;
		UpdateKillfeedEvent killfeedEvent{};
		killfeedEvent.victimId = victim;
		killfeedEvent.killerId = killer;
		killfeedEvent.weapon = static_cast<NetShared::DamageType>(damageType);
		killfeedEvent.dispatch();
	}
	break;
	default:
		if (m_playerObject)
			m_playerObject->onPlayerStateMessage(msgType, message); // forward message
		break;
	}
}

void PlayerState::_draw(const float4x4& matrix)
{
	// Object not visible
}

void PlayerState::_update(float dt)
{
	if (isHost()) {
		regenerateHealth(dt);
		handleRespawning(dt);
	}
}

void PlayerState::setupEnemy(const PlayerData& data)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	bool isTeammate = (data.teamIndex == scene.getPlayer().getPlayerState()->getData().teamIndex);
	float3 pos = float3::Zero;
	DirectX::SimpleMath::Quaternion rot = DirectX::SimpleMath::Quaternion::Identity;
	float3 dir = float3(0, 0, 1);
	std::shared_ptr<EnemyPlayer> enemy = std::make_shared<EnemyPlayer>(this, data.name, pos, rot, dir, data.teamColor, data.health, isTeammate);
	scene.addGameObject(enemy);
	enemy->initialize(&scene);
	m_playerObject = enemy.get();
}

bool PlayerState::assertHost() const
{
	bool isHost = NetworkObjectIdentifier::isHost();
	if (!isHost) {
		ErrorLogger::log("Called host function when not host!");
	}
	return !isHost;
}

void PlayerState::setHealth(float health)
{
	float previousHealth = m_data.health;
	m_data.health = health;
	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::SetHealth, NetworkMessageDestination::Clients);
		msg << m_data.health;
		msg.send();
		if (previousHealth != m_data.health)
			onHealthChanged(previousHealth);
	}
}

void PlayerState::setBag(int score)
{
	int previousBag = m_data.scoreBag;
	m_data.scoreBag = score;
	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::SetBagScore, NetworkMessageDestination::Clients);
		msg << m_data.scoreBag;
		msg.send();
		if (previousBag != m_data.scoreBag)
			onBagChanged(previousBag);
	}
}

void PlayerState::setBank(int score)
{
	int previousBank = m_data.scoreBank;
	m_data.scoreBank = score;
	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::SetBankScore, NetworkMessageDestination::Clients);
		msg << m_data.scoreBank;
		msg.send();
		if (previousBank != m_data.scoreBank)
			onBankChanged(previousBank);
	}
}

void PlayerState::setKills(int kills)
{
	m_data.nrOfkills = kills;
	if (NetworkObjectIdentifier::isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::SetKills, NetworkMessageDestination::Clients);
		msg << kills;
		msg.send();
	}
}

void PlayerState::regenerateHealth(float dt)
{
	bool fullHealth = (getHealth() == getMaxHealth());
	if (isAlive() && !fullHealth)
	{
		bool isRegeneratingPreviously = (m_regenTimer >= m_regenTimerThreshold);
		m_regenTimer = Clamp<float>(m_regenTimer + dt, 0.f, m_regenTimerThreshold);
		bool isRegenerating = (m_regenTimer >= m_regenTimerThreshold);
		if (!isRegeneratingPreviously && isRegenerating)
		{
			onRegenerate(true);
		}
		if (isRegenerating) {
			float newHealth = Clamp<float>(m_data.health + m_regenRate * dt, 0.f, m_data.maxHealth);
			setHealth(newHealth);
		}
	}
	else {
		resetRegen();
	}
}

void PlayerState::resetRegen()
{
	if (m_regenTimer > 0.f) {
		bool wasRegenerating = (m_regenTimer >= m_regenTimerThreshold);
		m_regenTimer = 0.f;
		if (wasRegenerating) {
			onRegenerate(false);
		}
	}
}

PlayerObject* PlayerState::getPlayerObject() const
{
	return m_playerObject;
}

const PlayerData& PlayerState::getPlayerData() const
{
	return m_data;
}

ClientID PlayerState::getClientId() const
{
	return m_data.clientId;
}

float PlayerState::getMaxHealth() const
{
	return m_data.maxHealth;
}

float PlayerState::getHealth() const
{
	return m_data.health;
}

int PlayerState::getBagScore() const
{
	return m_data.scoreBag;
}

void PlayerState::giveBagScore(int score)
{
	if (NetworkObjectIdentifier::isHost()) {
		setBag(m_data.scoreBag + score);

		if (getClientId() == Network::getInstance()->getClientId())
			Network::getInstance()->getStatsManager().userStat_incrementMineralsCollected(score);
	}
	else {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Request_GiveBagScore, NetworkMessageDestination::Host);
		msg << score;
		msg.send();
	}
}

int PlayerState::getBankScore() const
{
	return m_data.scoreBank;
}

void PlayerState::giveBankScore(int score)
{
	if (NetworkObjectIdentifier::isHost()) {
		int actualScore = min(score, m_data.scoreBag); // clamp to bag amount
		// transfer score
		setBag(m_data.scoreBag - actualScore);
		setBank(m_data.scoreBank + actualScore);

		if (getClientId() == Network::getInstance()->getClientId())
			Network::getInstance()->getStatsManager().userStat_incrementMineralsDeposited(score);
	}
	else {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Request_GiveBankScore, NetworkMessageDestination::Host);
		msg << score;
		msg.send();
	}
}

bool PlayerState::isAlive() const
{
	return m_data.health > 0.f;
}

void PlayerState::earnKill()
{
	if (NetworkObjectIdentifier::isHost()) {
		setKills(m_data.nrOfkills + 1);

		if (getClientId() == Network::getInstance()->getClientId())
			Network::getInstance()->getStatsManager().userStat_incrementKills(1);
	}
	else {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Request_EarnKill, NetworkMessageDestination::Host);
		msg.send();
	}
}

void PlayerState::dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback)
{
	// Don't generate event when hitting dead bodies
	if (!isAlive())
		return;

	// Dispatch PlayerDamagedEvent
	PlayerDamagedEvent event;
	event.damage = damage;
	event.sourceId = sourceID;
	event.targetId = getClientId();
	event.damageType = (int)damageType;
	event.dispatch();

	if (NetworkObjectIdentifier::isHost()) {
		const bool validDamageAgainstOpponent = damage > 0.0f && sourceID != CLIENT_ID_NULL && sourceID != getClientId();
		const bool isTeamsMode = Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().isTeams();
		if (validDamageAgainstOpponent && isTeamsMode) {
			const std::vector<std::shared_ptr<PlayerState>>& playerStates = *getScene()->getGameObjects<PlayerState>();
			auto sourceStateIter = std::find_if(playerStates.begin(), playerStates.end(), [=](const std::shared_ptr<PlayerState>& state) {
				return state->getClientId() == sourceID;
				});
			if (sourceStateIter != playerStates.end()) {
				const int sourceTeam = (*sourceStateIter)->getData().teamIndex;
				const int targetTeam = m_data.teamIndex;
				if (sourceTeam >= 0 && targetTeam >= 0 && sourceTeam == targetTeam)
					return;
			}
		}

		float newHealth = Clamp<float>(m_data.health - damage, 0, m_data.maxHealth);
		setHealth(newHealth);
		resetRegen();
		onKnockback(knockback);

		if (validDamageAgainstOpponent)
		{
			if (sourceID == Network::getInstance()->getClientId())
			{
				RenderHitMarkerEvent hitmarkerEvent;
				hitmarkerEvent.weapontype = damageType;
				hitmarkerEvent.dispatch();
			}

			ObjectMessage hitmarkerMessage = createInternalMessage((int)PlayerStateMessage::RenderHitmarker, NetworkMessageDestination::Clients);
			hitmarkerMessage << sourceID << static_cast<int>(damageType);
			hitmarkerMessage.send();
		}


		if (!isAlive()) {
			onDeath();

			if (sourceID != getClientId()) { // don't give kill to self
				const std::vector<std::shared_ptr<PlayerState>>& playerStates = *getScene()->getGameObjects<PlayerState>();
				auto stateIter = std::find_if(playerStates.begin(), playerStates.end(), [=](const std::shared_ptr<PlayerState>& state) { return state->getClientId() == sourceID; });
				if (stateIter != playerStates.end()) {
					(*stateIter)->earnKill();

					{ // check long range kill
						const float longRangeThreshold = 5.f;
						const float validLongRangeKill = float3::Distance(getPlayerObject()->getPosition(), (*stateIter)->getPlayerObject()->getPosition()) >= longRangeThreshold;
						if (validLongRangeKill)
							(*stateIter)->earnLongRangeKill();
					}
				}
			}

			ObjectMessage killfeedMessage = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::AddKillfeed, NetworkMessageDestination::All);
			killfeedMessage << m_data.clientId << sourceID << damageType;
			killfeedMessage.send();

			{ // check suicide
				const bool localPlayer = (getClientId() == Network::getInstance()->getClientId());
				const bool isSuicide = (sourceID == getClientId());
				if (localPlayer && isSuicide) {
					Network::getInstance()->getStatsManager().earnAchievement(StatsManager::Achievement::suicide);
					Network::getInstance()->getStatsManager().uploadStats(); // trigger achievement
				}
			}
		}
	}
	else
	{
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Request_DealDamage, NetworkMessageDestination::Host);
		msg << damage << sourceID << (int)damageType << knockback;
		msg.send();
	}
}

void PlayerState::syncDepositEffect(bool enabled, float3 target)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Deposit, NetworkMessageDestination::Clients);
	msg << enabled << target;
	msg.send();
}

void PlayerState::syncGrappleStart(float3 pos, float3 dir)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::StartGrappling, NetworkMessageDestination::Clients);
	msg << pos << dir;
	msg.send();
}

void PlayerState::syncGrappleStop()
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::StopGrappling, NetworkMessageDestination::Clients);
	msg.send();
}

void PlayerState::syncDrillFlamer(bool active)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::DrillFlamer, NetworkMessageDestination::Clients);
	msg << active;
	msg.send();
}

void PlayerState::owner_earnLongRangeKill()
{
	if (getClientId() == Network::getInstance()->getClientId())
		Network::getInstance()->getStatsManager().userStat_incrementLongRangeKills(1);
}

const ServerToClient::ScoreboardEntry PlayerState::getScoreboardEntry() const
{
	ServerToClient::ScoreboardEntry entry;
	entry.id = m_data.clientId;
	entry.playerName = m_data.name;
	entry.inventoryScore = m_data.scoreBag;
	entry.bankedScore = m_data.scoreBank;
	entry.teamIndex = m_data.teamIndex;
	entry.kills = m_data.nrOfkills;
	entry.deaths = m_data.nrOfDeaths;
	entry.loadout = m_data.loadoutInfo;
	return entry;
}

void PlayerState::initialize(const PlayerData& data, PlayerObject* playerPtr)
{
	if (assertHost())
		return;

	m_isInitialized = true;
	m_data = data;
	m_playerObject = playerPtr;

	{ // send initialize message
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::Initialize, NetworkMessageDestination::Clients);
		msg << data;
		msg.send();
	}
}

bool PlayerState::isInitialized() const
{
	return m_isInitialized;
}

float3 calcSuitableSpawnPoint(Scene* scene)
{
	std::vector<float3> enemyPositions;
	enemyPositions.reserve(7);
	for (const auto& enemy : *scene->getGameObjects<EnemyPlayer>())
	{
		// todo: filter teammates? How to get data?
		if (enemy->isAlive())
			enemyPositions.push_back(enemy->getPosition());
	}
	for (const auto& enemy : *scene->getGameObjects<BotPlayer>())
	{
		if (enemy->isAlive())
			enemyPositions.push_back(enemy->getPosition());
	}

	auto getStructurePoint = [&structurePoints = scene->m_mc->getStructurePoints(), size = scene->m_mc->getStructurePoints().size()]
		{
			return structurePoints.at(rand() % size).pos;
		};
	auto calcSuitability = [&enemyPositions](const float3& pos)
		{
			constexpr float c_minDistance = 3.f;  // minimum distance from enemies
			constexpr float c_maxDistance = 12.f; // we also don't want to spawn too far away
			constexpr float c_goodDistance = 8.f; // ballpart 

			float suitability = 0.f;
			for (const auto& enemyPos : enemyPositions)
			{
				float dist = (pos - enemyPos).Length();
				if (dist < c_minDistance)
					return 0.f; // too close to enemy, discard point
				else if (dist < c_maxDistance)
					suitability += 1 - std::abs(c_goodDistance - dist) / (c_maxDistance - c_minDistance);
			}
			return suitability;
		};

	float3 mostSuitablePos = getStructurePoint();
	float bestSuitability = calcSuitability(mostSuitablePos);

	constexpr int c_maxAttempts = 100;		// don't take too long
	constexpr int c_minGoodAttempts = 10;   // but also don't take first best. 
	int suitableCount = 0;
	for (int i = 0; i < c_maxAttempts; ++i)
	{
		auto pos = getStructurePoint();
		float points = calcSuitability(pos);
		if (points > 0.f)
		{
			if (points > bestSuitability)
			{
				mostSuitablePos = pos;
				bestSuitability = points;
			}

			if (++suitableCount >= c_minGoodAttempts)
				break; // found enough suitable points, stop searching
		}
	}

	return mostSuitablePos;
}

void PlayerState::handleRespawning(float dt)
{
	bool isDead = !isAlive();
	if (isDead) {
		m_respawnTimer = m_respawnTimer + dt;
		if (m_respawnTimer >= m_respawnTime) {
			m_respawnTimer = 0.f;

			setHealth(getMaxHealth());

			float3 respawnPoint = calcSuitableSpawnPoint(getScene());
			onRespawn(respawnPoint);
		}
	}
	else {
		m_respawnTimer = 0.f;
	}
}

void PlayerState::updateEnemy(const UpdateEnemyData& data)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::UpdateEnemy, NetworkMessageDestination::Clients, false);
	msg << data;
	msg.send();
}

void PlayerState::syncAnimation(UINT64 animationEventId)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::UpdateAnimation, NetworkMessageDestination::Clients, false);
	msg << animationEventId;
	msg.send();
}

void PlayerState::syncRightArmAnim(int anim, float speed, int mode)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::RightArmAnimation, NetworkMessageDestination::Clients, false);
	msg << anim << speed << mode;
	msg.send();
}

void PlayerState::onHealthChanged(float previousHealth)
{
	if (m_playerObject)
		m_playerObject->onHealthChanged(previousHealth);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::OnHealthChanged, NetworkMessageDestination::Clients);
		msg << previousHealth;
		msg.send();
	}
}

void PlayerState::onBagChanged(int previousBag)
{
	if (m_playerObject)
		m_playerObject->onBagChanged(previousBag);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::OnBagChanged, NetworkMessageDestination::Clients);
		msg << previousBag;
		msg.send();
	}
}

void PlayerState::onBankChanged(int previousBank)
{
	if (m_playerObject)
		m_playerObject->onBankChanged(previousBank);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::OnBankChanged, NetworkMessageDestination::Clients);
		msg << previousBank;
		msg.send();
	}
}

void PlayerState::onDeath()
{
	if (m_playerObject)
		m_playerObject->onDeath();

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::OnDeath, NetworkMessageDestination::Clients);
		msg.send();

	}

	if (getClientId() == Network::getInstance()->getClientId())
		Network::getInstance()->getStatsManager().userStat_incrementDeaths(1);

	// Increment death count (Note: incrementation of kill count is done in dealDamage func)
	m_data.nrOfDeaths++;
	// Lose half score
	int lostScore = getBagScore() / 2;
	setBag(getBagScore() - lostScore);

	// Spawn Drop
	const bool isHostOfMatch = Network::getInstance()->getGameConnectionType() == GameConnectionType::Host;
	if (isHostOfMatch && lostScore > 0) {
		std::shared_ptr<GameObject> obj = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_BagDrop, m_playerObject->getPosition());
		MineralDrop* drop = dynamic_cast<MineralDrop*>(obj.get());
		MineralDrop::InitParams params;
		params.minerals = lostScore;
		params.dropSource = getClientId();
		drop->init(params);
	}
}

void PlayerState::onRespawn(float3 position)
{
	if (m_playerObject)
		m_playerObject->onRespawn(position);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::OnRespawn, NetworkMessageDestination::Clients);
		msg << position;
		msg.send();
	}
}

void PlayerState::onRegenerate(bool isStarting)
{
	if (m_playerObject)
		m_playerObject->onRegenerate(isStarting);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::OnRegenerate, NetworkMessageDestination::Clients);
		msg << isStarting;
		msg.send();
	}
}

void PlayerState::onKnockback(float3 knockback)
{
	if (m_playerObject)
		m_playerObject->onKnockback(knockback);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::OnKnockback, NetworkMessageDestination::Clients);
		msg << knockback;
		msg.send();
	}
}

void PlayerState::syncRightArmReset()
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::RightArmReset, NetworkMessageDestination::Clients, false);
	msg.send();
}

void PlayerState::syncJetpackThruster(bool active)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::JetpackThruster, NetworkMessageDestination::Clients);
	msg << active;
	msg.send();
}

void PlayerState::syncJetpackDash(float3 direction)
{
	if (assertHost())
		return;

	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)PlayerStateMessage::JetpackDash, NetworkMessageDestination::Clients);
	msg << direction;
	msg.send();
}

void PlayerState::imgui_cheatSheet()
{
	static float s_damage = 50.f;
	if (ImGui::Button("Deal Damage")) {
		dealDamage(s_damage, Network::getInstance()->getClientId(), NetShared::DamageType::Pickaxe, float3::Zero);
	}
	ImGui::SameLine();
	ImGui::InputFloat("Damage", &s_damage);

	static int s_bagCount = 1;
	if (ImGui::Button("Give To Bag")) {
		giveBagScore(s_bagCount);
	}
	ImGui::SameLine();
	ImGui::InputInt("Minerals##1", &s_bagCount);

	static int s_bankCount = 1;
	if (ImGui::Button("Transfer To Bank")) {
		giveBankScore(s_bankCount);
	}
	ImGui::SameLine();
	ImGui::InputInt("Minerals##2", &s_bankCount);
}

PlayerState::PlayerState() : GameObject(Identifier::GetClassID<PlayerState>(), PhysicsType::None)
{
	ECS_Entity::addComponent(static_cast<I_Player*>(this));
}
