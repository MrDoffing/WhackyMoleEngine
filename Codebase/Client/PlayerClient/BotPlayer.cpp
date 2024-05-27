#include "pch.h"
#include "BotPlayer.h"
#include "Scene.h"
#include "IOHandler.h"

void BotPlayer::setBombThrowLocation(float3 position)
{
	if (!m_bombThrow_hasTarget || m_bombThrow_targetPosition != position) {
		m_bombThrow_targetPosition = position;
		m_bombThrow_hasPath = false;
	}
	m_bombThrow_hasTarget = true;
}

void BotPlayer::clearBombThrowLocation()
{
	m_bombThrow_hasTarget = false;
	m_bombThrow_hasPath = false;
}

void BotPlayer::evaluateOption(const GoalOption& option, std::list<GoalOption>& goalOptions)
{
	if (goalOptions.size() > 0 && option.score <= goalOptions.back().score)
		return;
	bool inserted = false;
	for (std::list<GoalOption>::iterator iter = goalOptions.begin(); iter != goalOptions.end(); iter++)
	{
		if (option.score > iter->score) {
			goalOptions.insert(iter, option);
			inserted = true;
			break;
		}
	}
	if (!inserted && goalOptions.size() < m_maxGoalOptions) {
		goalOptions.push_back(option);
	}
	if (goalOptions.size() >= m_maxGoalOptions) {
		goalOptions.pop_back();
	}
}

void BotPlayer::_draw(const float4x4& matrix)
{
	Scene* scene = SceneItem::getScene();
	UINT renderingSpace = DrawableAnimation::RenderingSpace::WorldSpace;
	if (scene->m_mc->isScannerActive() && scene->getPlayer().isPowerupActive(PowerupType::EnemyOnScanner) && !m_isTeammate)
		renderingSpace |= DrawableAnimation::RenderingSpace::ScanningSpace;
	m_animated_character.setRenderingSpace(renderingSpace);

	m_animated_character.draw();
	m_headlamp.draw();
	if (!m_dead) {
		m_meshMineralBag.draw(m_animated_character.getMatrix());
	}

	if (m_showDebugInfo) {
		// DEBUG Pathfinding
		for (int i = 0; i < (int)m_pathfinding_points.size() - 1; i++)
		{
			float3 color = (i % 2 ? float3(1, 0, 0) : float3(1, 0.5f, 0));
			if (i == 0)
				color = float3(0, 1, 0);
			if (m_pathfinding_index == i)
				color = float3(0, 0, 1);
			Graphics::getInstance()->debugDraw_line(m_pathfinding_points[i], m_pathfinding_points[i + 1], color);
		}

		{ // DEBUG current goal target
			float3 feetPos = getPosition();
			float3 bodyCentrePos = feetPos + float3(0, m_bodyCentreOffset, 0);
			float3 targetPos = bodyCentrePos;
			if (m_targetGoal.targetInstanceId != INSTANCE_ID_NULL) {
				std::shared_ptr<GameObject> target = getScene()->getGameObject(m_targetGoal.targetInstanceId);
				if (target.get())
					targetPos = target->getPosition();
			}
			Graphics::getInstance()->debugDraw_line(targetPos + float3(0.5f, 0, 0), targetPos + float3(-0.5f, 0, 0), float3(0, 1, 1));
			Graphics::getInstance()->debugDraw_line(targetPos + float3(0, 0.5f, 0), targetPos + float3(0, -0.5f, 0), float3(0, 1, 1));
			Graphics::getInstance()->debugDraw_line(targetPos + float3(0, 0, 0.5f), targetPos + float3(0, 0, -0.5f), float3(0, 1, 1));
		}
	}
}

void BotPlayer::initMineralBagParticleSystem()
{
	if (!isLinked())
		return;

	m_mineralBagParticleSystem = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_mineralBagParticleSystem->loadPreset("InventoryBagLeak");
	m_mineralBagParticleSystem->setEmitingState(false);

	for (int i = 0; i < m_mineralBagParticleSystem->getCacheCount(); i++) // iterate caches
	{
		std::shared_ptr<ParticleCache> cache = m_mineralBagParticleSystem->getCache(i);
		if (cache.get())
		{
			ParticleDescription& desc = cache->getDescription();
			desc.colors = Mineral::s_mineralColors;
		}
	}
}

void BotPlayer::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (BotKnockBackEvent::getEventID() == id)
	{
		const BotKnockBackEvent* data = static_cast<const BotKnockBackEvent*>(e);

		if (data->botID == m_clientId)
		{
			CharacterController::addForce(data->knockback);
			m_knockbackFrictionTimer = m_knockbackNoFrictionTime;

			/*std::cout << "Bot Knockback, Strength: " << data->knockback.Length() << " ";
			ErrorLogger::logFloat3("Direction", data->knockback);*/
		}
	}
}

void BotPlayer::calcPath(float3 endPosition)
{
	if (m_pathRequestId != 0)
		getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
	float3 startPosition = getPosition();
	if (m_pathfinding_points.size() > 0)
		startPosition = m_pathfinding_points.back();
	m_pathRequestId = getScene()->m_pathfindingManager.pushPathRequest(startPosition, endPosition, m_pathfindingParams_goto);
}

void BotPlayer::calcPath_fleeFrom(float3 avoidPosition)
{
	if (m_pathRequestId != 0)
		getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
	float3 startPosition = getPosition();
	if (m_pathfinding_points.size() > 0)
		startPosition = m_pathfinding_points.back();
	m_pathRequestId = getScene()->m_pathfindingManager.pushPathRequest(startPosition, avoidPosition, m_pathfindingParams_fleeFrom);
}

void BotPlayer::clearPath()
{
	m_pathfinding_points.clear();
	m_pathfinding_index = -1;
	m_pathfinding_stuckTimer = 0.f;
	m_pathfinding_furthestIndex = 0;
	if (m_pathRequestId != 0) {
		getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
		m_pathRequestId = 0;
	}
}


void BotPlayer::evaluateGoal()
{
	Scene* scene = getScene();
	if (scene == nullptr)
		return;

	/* Evaluate possible actions */
	/*
	Actions:
	 - Mining mineral
	 - Picking up shard
	 - Depositing at station
	*/

	std::list<GoalOption> goalOptions;
	const int maxGoalOptions = 5;

	const float scoreParam_mineralDistFactor = 3.f; // mineral score based on distance to player
	const float scoreParam_shardDistFactor = 5.f; // shard score based on distance to player
	const float scoreParam_stationDistFactor = 1.f; // station score based on distance to player
	const float scoreParam_dropDistFactor = 1.f; // station score based on distance to player
	const float scoreParam_enemyDistFactor = 1.f; // station score based on distance to player
	const float scoreParam_bagFactor = 0.6f; // bag score multiplier (before power)
	const float scoreParam_bagPower = 1.2f; // bag^x, non linear bag value
	const float scoreParam_distExp = 1.5f; // x^distToTarget, increasing distance have decreasing value

	if (!m_flightOrFight_mode) { // dont mine/deposit if in flight or fight mode
		{ // Evaluate - Mining mineral
			const std::vector<std::shared_ptr<Mineral>>* minerals = scene->getGameObjects<Mineral>();
			for (size_t i = 0; i < minerals->size(); i++)
			{
				std::shared_ptr<Mineral> mineral = minerals->at(i);
				TargetValueModification* targetModifier = getTargetModification(mineral->getID());
				float distToObj = (mineral->getPosition() - getPosition()).Length();
				float score = scoreParam_mineralDistFactor * pow(scoreParam_distExp, -distToObj); // negative exponential value (less score the further away it is)
				if (targetModifier)
					score *= targetModifier->scoreMultiplier;

				GoalOption option;
				option.state = BotState::SearchingMineral;
				option.score = score;
				option.targetInstanceId = mineral->getID();
				evaluateOption(option, goalOptions);
			}
		}

		{ // Evaluate - Picking up shard
			const std::vector<std::shared_ptr<MineralShard>>* shards = scene->getGameObjects<MineralShard>();
			for (size_t i = 0; i < shards->size(); i++)
			{
				std::shared_ptr<MineralShard> shard = shards->at(i);
				TargetValueModification* targetModifier = getTargetModification(shard->getID());
				bool isSleeping = shard->isSleeping(); // only evaluate sleeping shards (difficult to catch moving shards)
				if (isSleeping) {
					float distToObj = (shard->getPosition() - getPosition()).Length();
					float score = scoreParam_shardDistFactor * pow(scoreParam_distExp, -distToObj); // negative exponential value (less score the further away it is)
					if (targetModifier)
						score *= targetModifier->scoreMultiplier;

					GoalOption option;
					option.state = BotState::SearchingShard;
					option.score = score;
					option.targetInstanceId = shard->getID();
					evaluateOption(option, goalOptions);
				}
			}
		}

		{ // Evaluate - Depositing at station
			bool enoughToWin = (m_bagScore + m_bankScore > Client::getInstance()->m_lobbySettings.pointsGoal);
			float bagScore = pow(scoreParam_bagFactor * float(m_bagScore), scoreParam_bagPower);
			const std::vector<std::shared_ptr<DepositStation>>* stations = scene->getGameObjects<DepositStation>();
			for (size_t i = 0; i < stations->size(); i++)
			{
				std::shared_ptr<DepositStation> station = stations->at(i);
				TargetValueModification* targetModifier = getTargetModification(station->getID());
				float distToObj = (station->getPosition() - getPosition()).Length();
				float stationScore = scoreParam_stationDistFactor * pow(scoreParam_distExp, -distToObj); // negative exponential value (less score the further away it is)
				float score = bagScore * stationScore; // value of depositing is based on distance to station and is inreased with bag amount
				if (Client::getInstance()->m_gameState != ClientGameState::offline)
					score += (enoughToWin ? 999.f : 0.f); // if have enough to win then only deposit (score multiplier still affects it)
				if (targetModifier)
					score *= targetModifier->scoreMultiplier;

				GoalOption option;
				option.state = BotState::SearchingDepositStation;
				option.score = score;
				option.targetInstanceId = station->getID();
				evaluateOption(option, goalOptions);
			}
		}

		{ // Evaluate - Picking up drop
			float bagScore = pow(scoreParam_bagFactor * float(m_bagScore), scoreParam_bagPower);
			const std::vector<std::shared_ptr<MineralDrop>>* drops = scene->getGameObjects<MineralDrop>();
			for (size_t i = 0; i < drops->size(); i++)
			{
				std::shared_ptr<MineralDrop> drop = drops->at(i);
				TargetValueModification* targetModifier = getTargetModification(drop->getID());
				float distToObj = (drop->getPosition() - getPosition()).Length();
				float dropScore = scoreParam_dropDistFactor * drop->getMinerals() * pow(scoreParam_distExp, -distToObj); // negative exponential value (less score the further away it is)
				float score = bagScore * dropScore; // value of depositing is based on distance to station and is inreased with bag amount
				if (targetModifier)
					score *= targetModifier->scoreMultiplier;

				GoalOption option;
				option.state = BotState::SearchingDrop;
				option.score = score;
				option.targetInstanceId = drop->getID();
				evaluateOption(option, goalOptions);
			}
		}
	}

	{ // Evaluate - Hunt/Flee Player
		// dependent on
		// - distance to enemy
		// - mineral on enemy 
		// - healh on enemy
		// - mineral on bot
		// - health on bot

		// Enemy classes: BotPlayer, EnemyPlayer, PlayerClient

		std::vector<IPlayer*> players = getEnemyPlayers();
		for (size_t i = 0; i < players.size(); i++)
		{
			IPlayer* player = players[i];
			if (!player->isAlive())
				continue;
			float distance = (player->getObject()->getPosition() - getBodyPosition()).Length();
			float botHealthNorm = m_health / m_maxHealth;
			int botBagScore = m_bagScore;
			float enemyHealthNorm = player->getHealth() / player->getMaxHealth();
			int enemyBagScore = player->getBagScore();

			float distanceFactor = scoreParam_enemyDistFactor * pow(scoreParam_distExp, -distance); // negative exponential value (less score the further away it is)

			// Score for engaging player
			float healthDiff = Clamp<float>(botHealthNorm - enemyHealthNorm, -1.f, 1.f); // range: [-1, 1]
			float fightSuccess = 0.f; // range: [0, 1] // based on health diff, see https://www.desmos.com/calculator/b3lnbcgm3y
			if (healthDiff > 0)
				fightSuccess = pow(sin(abs(healthDiff) * DirectX::XM_PIDIV2), 1.f / 2.f) * 0.5f + 0.5f;
			else
				fightSuccess = 1.f - (pow(sin(abs(healthDiff) * DirectX::XM_PIDIV2), 1.f / 2.f) * 0.5f + 0.5f);
			float fightScore = enemyBagScore * fightSuccess * scoreParam_enemyDistFactor * pow(scoreParam_distExp, -distance); // what gain
			float fleeScore = botBagScore * (1.0f - fightSuccess) * scoreParam_enemyDistFactor * pow(10.f, -distance); // what loss (fleeing only valuable when closer to enemy)

			// Note: 
			// Score is divided into two different scores. It might be both beneficial to flee and to fight player but the bot needs to choose one.
			// Alt approach: 
			// Combine scores and take positive score as fight option and negative score as flee option.
			// This will better represent the value of a player engagment but if the score result in zero than the bot will choose neither.
			// It is better for the bot to evaluate both option seperately, than to cancel out the severity of the options by combining them.
			{ // evaluate fight option
				GoalOption fightOption;
				fightOption.state = BotState::HuntingPlayer;
				fightOption.score = fightScore;
				fightOption.targetInstanceId = player->getObject()->getID();
				evaluateOption(fightOption, goalOptions);
			}
			{ // evaluate flee option
				GoalOption fleeOption;
				fleeOption.state = BotState::FleePlayer;
				fleeOption.score = fleeScore;
				fleeOption.targetInstanceId = player->getObject()->getID();
				evaluateOption(fleeOption, goalOptions);
			}
		}
	}

	/* Choose Goal Option */
	bool currentGoalIsInOptions = false;
	for (const GoalOption& option : goalOptions) {
		if (m_targetGoal.state == option.state && m_targetGoal.targetInstanceId == option.targetInstanceId)
			currentGoalIsInOptions = true; // current goal is already in goal options. Dont change goal.
	}
	if (!currentGoalIsInOptions) {
		// calc score sum
		float optionScoreSum = 0.f;
		for (const GoalOption& option : goalOptions)
			optionScoreSum += option.score;
		// pick random option (more likely to pick higher score options)
		float randFactor = RandomFloat(0.f, optionScoreSum);
		bool pickedOption = false;
		GoalOption desiredOption;
		for (const GoalOption& option : goalOptions) {
			if (randFactor <= option.score) {
				// pick option
				desiredOption = option;
				pickedOption = true;
				break;
			}
		}
		if (pickedOption) {
			changeState(desiredOption);
		}
	}
}

void BotPlayer::updateState(double dt)
{
	m_timeInState += (float)dt;
	GameObject* target = getScene()->getGameObject(m_targetGoal.targetInstanceId).get();
	bool targetExists = (target && !target->isMarkedForDeletion() && target->isLinked());
	// update state
	switch (m_state)
	{
	case BotState::Idle: {

		break;
	}
	case BotState::SearchingDepositStation: {
		if (targetExists) {
			bool isDepositing = false;
			float distToTarget = (target->getPosition() - getBodyPosition()).Length();
			if (distToTarget < m_digReach) {
				// close enough to deposit
				// check if station is visible
				float3 rayPos = getHeadPosition();
				float3 rayTarget = target->getPosition() + target->getUp() * 0.05f; // check slightly above cart (raycast may hit terrain below cart otherwise)
				float3 rayDir = target->getPosition() - getHeadPosition();
				float rayDist = rayDir.Length();
				rayDir /= rayDist;
				float3 intersectPos, intersectNormal;
				if (mayUsePickaxe() && getScene()->m_mc->raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
					digArea(intersectPos);
				}
				else { // may deposit
					DepositStation* station = static_cast<DepositStation*>(target);
					// handle deposit
					if (m_bagScore > 0 && station->getActive()) {
						isDepositing = true;
						m_depositEffect.setTarget(station->getPosition() + float3(0, 0.2f, 0));
						if (m_depositLogic.update(dt)) {
							// store mineral
							int count = 1;
							if (Client::getInstance()->m_gameState == ClientGameState::offline) {
								m_bankScore += count;
								m_bagScore -= count;
							}
							else {
								Client::getInstance()->depositMinerals(getClientId(), station->getStationId(), count);
							}
						}
					}
					else {
						changeState_idle();
					}
				}
			}
			else if (m_pathfinding_index == -1 && m_pathRequestId == 0) {
				// find valid standing position to deposit
				float checkRadius = 0.5f;
				float3 targetPosition = target->getPosition();
				float3 walkablePos;
				float angleThreshold = acos(0.6f);
				if (getScene()->m_mc->findWalkablePosInArea(targetPosition, checkRadius, angleThreshold, walkablePos)) {
					calcPath(walkablePos);
				}
				else {
					// bad station
					failedState();
				}
			}
			m_depositEffect.setIfDepositing(isDepositing);
			m_depositLogic.setDepositState(isDepositing);
		}
		else
			changeState_idle();
		break;
	}
	case BotState::SearchingMineral: {
		if (targetExists) {
			bool hasWalkPath = (m_pathfinding_index != -1 || m_pathRequestId != 0);
			float3 targetPosition = target->getPosition() + target->getForward() * 0.05f; // check slightly above mineral (forward for mineral), as raycast often hits terrain under mineral.
			float distToTarget = (targetPosition - getBodyPosition()).Length();
			if (distToTarget < m_digReach) {
				// close enough to mine
				if (mayUsePickaxe()) {
					// check if mineral is visible
					float3 rayPos = getHeadPosition();
					float3 rayTarget = target->getPosition() + target->getForward() * 0.05f; // check slightly above mineral (forward for mineral), as raycast often hits terrain under mineral.
					float3 rayDir = rayTarget - getHeadPosition();
					float rayDist = rayDir.Length();
					rayDir /= rayDist;
					float3 intersectPos, intersectNormal;
					if (getScene()->m_mc->raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
						digArea(intersectPos);
					}
					else {
						Mineral* mineral = static_cast<Mineral*>(target);
						// calc score gained
						int shardPre = mineral->getRemainingShards();
						mineral->takeDamage(m_pickaxeDamageToMineral);
						int shardPost = mineral->getRemainingShards();
						int score = shardPre - shardPost;
						giveBagScore(score);

						// use pickaxe
						usePickaxe();
						bool mineralDepleted = (shardPost == 0);
						if (mineralDepleted) {
							changeState_idle();
						}
					}
				}
			}
			else if (!hasWalkPath) {
				// find valid standing position to mine mineral
				float checkRadius = 0.5f;
				float3 targetPosition = target->getPosition() + float3(0, -checkRadius / 2.f, 0);
				float3 walkablePos;
				float angleThreshold = acos(0.6f);
				if (getScene()->m_mc->findWalkablePosInArea(targetPosition, checkRadius, angleThreshold, walkablePos)) {
					calcPath(walkablePos);
				}
				else {
					// bad mineral
					failedState();
				}
			}
		}
		else
			changeState_idle();
		break;
	}
	case BotState::SearchingShard: {
		if (targetExists) {
			if (m_pathfinding_index == -1 && m_pathRequestId == 0) {
				// move to shard
				float checkRadius = 0.4f;
				float3 targetPosition = target->getPosition();
				float3 walkablePos;
				float angleThreshold = acos(0.6f);
				if (getScene()->m_mc->findWalkablePosInArea(targetPosition, checkRadius, angleThreshold, walkablePos)) {
					calcPath(walkablePos);
				}
				else {
					// bad mineral
					failedState();
				}
			}
		}
		else
			changeState_idle();
		break;
	}
	case BotState::SearchingDrop: {
		if (targetExists) {
			if (m_pathfinding_index == -1 && m_pathRequestId == 0) {
				// move to drop
				float checkRadius = 0.4f;
				float3 targetPosition = target->getPosition();
				float3 walkablePos;
				float angleThreshold = acos(0.6f);
				if (getScene()->m_mc->findWalkablePosInArea(targetPosition, checkRadius, angleThreshold, walkablePos)) {
					calcPath(walkablePos);
				}
				else {
					// bad mineral
					failedState();
				}
			}
		}
		else
			changeState_idle();
		break;
	}
	case BotState::HuntingPlayer: {
		IPlayer* playerTarget = getIPlayer(m_targetGoal.targetInstanceId);
		target = (playerTarget ? playerTarget->getObject() : nullptr);
		if (playerTarget == nullptr)
			changeState_idle();
		else if(!playerTarget->isAlive()) // if is dead
			changeState_idle();
		else {
			float3 targetPosition = target->getPosition();
			float distToTarget = (targetPosition - getBodyPosition()).Length();
			if (distToTarget < m_attackReach) {
				// close enough to attack
				if (mayUsePickaxe()) {
					// check if target is visible
					float3 rayPos = getHeadPosition();
					float3 rayTarget = targetPosition; // might need to adjust location
					float3 rayDir = rayTarget - getHeadPosition();
					float rayDist = rayDir.Length();
					rayDir /= rayDist;
					float3 intersectPos, intersectNormal;
					if (getScene()->m_mc->raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
						digArea(intersectPos);
					}
					else {
						// damage player
						float3 knockback = targetPosition - getPosition();
						knockback.Normalize();
						playerTarget->dealDamage(m_pickaxeDamage, getClientId(), NetShared::DamageType::Pickaxe, knockback * m_pickaxeKnockBackStrength);
						// use pickaxe
						usePickaxe();
					}
				}
			}

			if (distToTarget >= m_attackReach)
				setBombThrowLocation(targetPosition);
			else
				clearBombThrowLocation();

			if (m_pathfinding_index == -1 && m_pathRequestId == 0) {
				// move to target
				float checkRadius = 0.8f;
				float3 targetPosition = target->getPosition();
				float3 walkablePos;
				float angleThreshold = acos(0.6f);
				if (getScene()->m_mc->findWalkablePosInArea(targetPosition, checkRadius, angleThreshold, walkablePos)) {
					calcPath(walkablePos);
				}
				else {
					// abort state
					changeState_idle();
				}
			}
		}
		break;
	}
	case BotState::FleePlayer: {
		IPlayer* playerTarget = getIPlayer(m_targetGoal.targetInstanceId);
		target = (playerTarget ? playerTarget->getObject() : nullptr);
		if (playerTarget == nullptr)
			changeState_idle();
		else {
			float3 targetPosition = target->getPosition();
			float distToTarget = (targetPosition - getBodyPosition()).Length();
			if (distToTarget < m_attackReach) {
				// close enough to attack
				if (mayUsePickaxe()) {
					// check if target is visible
					float3 rayPos = getHeadPosition();
					float3 rayTarget = targetPosition; // might need to adjust location
					float3 rayDir = rayTarget - getHeadPosition();
					float rayDist = rayDir.Length();
					rayDir /= rayDist;
					float3 intersectPos, intersectNormal;
					if (getScene()->m_mc->raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
						digArea(intersectPos);
					}
					else {
						// damage player
						float3 knockback = targetPosition - getPosition();
						knockback.Normalize();
						playerTarget->dealDamage(m_pickaxeDamage, getClientId(), NetShared::DamageType::Pickaxe, knockback * m_pickaxeKnockBackStrength);
						// use pickaxe
						usePickaxe();
					}
				}
			}

			if (distToTarget >= m_attackReach)
				setBombThrowLocation(targetPosition);
			else
				clearBombThrowLocation();

			if (m_pathfinding_index == -1 && m_pathRequestId == 0) {
				calcPath_fleeFrom(target->getPosition());
			}
		}
		break;
	}
	}
}

void BotPlayer::updatePathfinding(double dt)
{
	{ // handle pathfinding requests
		std::vector<float3> pathPoints;
		if (getScene()->m_pathfindingManager.popPathRequest(m_pathRequestId, pathPoints)) {
			m_pathRequestId = 0;
			if (pathPoints.size() > 0)
			{
				// append extended path
				m_pathfinding_points.insert(m_pathfinding_points.end(), pathPoints.begin(), pathPoints.end());
				// erase traversed path
				if (m_pathfinding_index != -1 && m_pathfinding_index > 0)
					m_pathfinding_points.erase(m_pathfinding_points.begin(), m_pathfinding_points.begin() + m_pathfinding_index);
				m_pathfinding_index = 0;
			}
			else {
				// failed to pathfind
				failedState();
			}
		}
	}

	// follow pathfinding
	if (m_pathfinding_enabled && m_pathfinding_points.size() > 0 && m_pathfinding_index != -1) {
		if (m_pathfinding_index >= 0 && m_pathfinding_index < m_pathfinding_points.size()) {
			MarchingCubeHandler& mc = *getScene()->m_mc.get();

			float3 nextPos = m_pathfinding_points[m_pathfinding_index];
			float3 toTarget = nextPos - getBodyPosition();
			float distToTarget = (getBodyPosition() - nextPos).Length();
			toTarget /= distToTarget; // normalize
			if (distToTarget < m_pathfinding_pathingDistThreshold) {
				m_pathfinding_index++;
				if (m_pathfinding_index == m_pathfinding_points.size()) {
					// Reach destination
					clearPath();
				}
			}
			else if (distToTarget > m_pathfinding_lostPathingThreshold) {
				// try and find closer path node
				float shortestDist = 0;
				int shortestIdx = 0;
				for (size_t i = 0; i < m_pathfinding_points.size(); i++)
				{
					float dist = (getBodyPosition() - m_pathfinding_points[i]).Length();
					if (i == 0 || dist < shortestDist) {
						shortestIdx = (int)i;
						shortestDist = dist;
					}
				}
				if (shortestDist < m_pathfinding_lostPathingThreshold) {
					// change current path node
					m_pathfinding_index = shortestIdx;
				}
				else {
					// too far away from path
					// abort state
					changeState_idle();
				}
			}
			else {
				if (m_movementState == MovementState::Ground) {
					m_waitForGround = false;

					float3 horizontalDirection = Normalize(toTarget * float3(1, 0, 1));
					setVelocity(horizontalDirection * m_movementSpeed);

					// jump if target is high up (relative body position)
					if (toTarget.Dot(float3::Up) > m_slopeLimit) {
						jump();
					}
					{ // jump if slope infront of feet
						float3 rayPos = getFeetPosition() + float3(0, 0.1f, 0); // knee position
						float3 rayDir = horizontalDirection;
						float rayDist = 0.2f;
						float3 intersectPos, intersectNormal;
						bool hit = false;
						bool hitSlope = false;
						if (mc.shortRaycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
							hit = true;
							float isStrongSlope = (intersectNormal.Dot(float3::Up) < m_slopeLimit_jump);
							if (isStrongSlope) {
								hitSlope = true;
								jump();
							}
						}
						if (m_showDebugInfo)
							Graphics::getInstance()->debugDraw_line(rayPos, rayPos + rayDir * 0.2f, hit ? (hitSlope ? float3(1, 0, 0) : float3(1, 1, 0)) : float3(0, 0, 1));
					}
				}
				else if (m_movementState == MovementState::Slope) {
					// do nothing, just slide down
					m_waitForGround = true;
				}
				else if (m_movementState == MovementState::Air) {
					if (m_waitForGround) { // wait until touched ground (fixed issues with getting stuck on slopes)
						// in air
						// horizontal movement
						float3 desiredDirection = Normalize(toTarget * float3(1, 0, 1));
						float3 desiredVelocity = desiredDirection * m_movementSpeed;
						if (desiredVelocity.Length() > 0)
						{
							float speedInDir = getVelocity().Dot(desiredDirection);
							float3 flatVelocity = getVelocity() - speedInDir * desiredDirection;
							if (speedInDir < m_movementSpeed)
							{
								float speedDiff = m_movementSpeed - speedInDir;
								float newSpeed = speedInDir + speedDiff * (1 - (float)pow(m_inAirAcceleration, dt));
								setVelocity(flatVelocity + newSpeed * desiredDirection);
							}
						}
					}
				}

				{ // handle stuck logic
					// Note: params will be reset in clearPath() method.
					// check furthest index
					if (m_pathfinding_index > m_pathfinding_furthestIndex) {
						// reached new path node index
						m_pathfinding_furthestIndex = m_pathfinding_index;
						m_pathfinding_stuckTimer = 0.f;
					}
					// update timer
					m_pathfinding_stuckTimer += (float)dt;
					if (m_pathfinding_stuckTimer > m_pathfinding_stuckTime) {
						// is stuck in path
						m_pathfinding_stuckTimer = 0.f;
						m_pathfinding_furthestIndex = 0;
						// abort state
						changeState_idle();
						if (m_showDebugInfo)
							std::cout << "Stuck in path. Aborting State." << std::endl;
					}
				}
			}

			if (mayUsePickaxe()) { // destroy area infront if too much terrain
				float3 areaPosCheck = getBodyPosition() + toTarget * m_digAreaCheck_dist;
				float avgTerrainValue = mc.getAvgNormTerrainValueInArea(areaPosCheck, m_digAreaCheck_radius);
				if (m_showDebugInfo && m_digAreaCheck_showSphere)
					Graphics::getInstance()->debugDraw_model("sphere.fbx", areaPosCheck, DirectX::SimpleMath::Quaternion::Identity, float3(m_digAreaCheck_radius), float3(1.f));
				if (avgTerrainValue > m_digAreaCheck_digThreshold) {
					digArea(areaPosCheck);
				}
			}
			if (mayUsePickaxe()) { // destroy terrain infront if blocking path
				float3 rayPos = getBodyPosition();
				float3 rayDir = (nextPos - rayPos); // body pos to next pos
				float rayDist = rayDir.Length();
				rayDir /= rayDist; // normalize
				float3 intersectPos, intersectNormal;
				if (mc.shortRaycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
					digArea(intersectPos);
				}
			}
		}
	}
}

void BotPlayer::changeState(const GoalOption& goal)
{
	m_state = goal.state;
	m_targetGoal = goal;

	clearPath();

	m_depositEffect.setIfDepositing(false);
	m_depositLogic.reset();

	m_timeInState = 0.f;

	discardHeldBomb();
}

void BotPlayer::changeState_idle() {
	GoalOption goal;
	goal.state = BotState::Idle;
	changeState(goal);
}

void BotPlayer::failedState()
{
	if (m_targetGoal.targetInstanceId != INSTANCE_ID_NULL) {
		TargetValueModification* targetMod = getTargetModification(m_targetGoal.targetInstanceId);
		if (targetMod) {
			targetMod->scoreMultiplier *= 0.5f;
		}
		else {
			TargetValueModification newModifier;
			newModifier.id = m_targetGoal.targetInstanceId;
			newModifier.scoreMultiplier *= 0.5f;
			m_targetModifications.push_back(newModifier);
		}
	}

	// abort state
	changeState_idle();
}

BotPlayer::TargetValueModification* BotPlayer::getTargetModification(InstanceID id)
{
	for (TargetValueModification& i : m_targetModifications)
	{
		if (i.id == id)
			return &i;
	}
	return nullptr;
}

void BotPlayer::triggerFlightOrFight()
{
	m_flightOrFight_mode = true;
	m_flightOrFight_timer = m_flightOrFight_duration;
	evaluateGoal(); // reevaluate goal
}

bool BotPlayer::mayUsePickaxe() const
{
	return m_pickaxeTimer == 0.f;
}

bool BotPlayer::mayUseBomb() const
{
	return m_bombCooldownTimer == 0.f;
}

void BotPlayer::usePickaxe()
{
	m_pickaxeTimer = m_pickaxeInterval;
	setAnimation(NetShared::AnimationEvent::AnimationType::Dig, false, 3.2f);
	m_waitForAnimation = true;
}

void BotPlayer::cookBomb()
{
	Dynamite* bomb = static_cast<Dynamite*>(getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Bomb).get());
	bomb->init(getClientId(), Dynamite::BombType::Bomb);
	bomb->physicsActive(false);
	bomb->setHeld(true);
	bomb->ignite(m_bombFuseTime);

	m_heldBombInstanceId = bomb->getID();
	m_heldBomb = bomb;
	m_bombCooldownTimer = m_bombCooldown; // start cooldown (doesnt decrease until thrown)
}

void BotPlayer::throwHeldBomb(float3 throwVelocity)
{
	if (m_heldBomb == nullptr)
		return;

	m_heldBomb->physicsActive(true);
	m_heldBomb->setHeld(false);
	m_heldBomb->addForce(throwVelocity, physx::PxForceMode::eVELOCITY_CHANGE); // ignores mass of object

	m_heldBomb = nullptr;
	m_heldBombInstanceId = INSTANCE_ID_NULL;

	clearBombThrowLocation();
}

bool BotPlayer::discardHeldBomb()
{
	if (m_heldBomb == nullptr)
		return false;

	// throw at random direction.
	float3 throwLocation = m_heldBomb->getPosition();
	size_t attempts = 5;
	for (size_t i = 0; i < attempts; i++)
	{
		float3 randomThrow = Normalize(RandomFloat3(-1.f, 1.f));
		randomThrow *= m_bombThrowStrength;
		bool isLastAttempt = (i == attempts - 1);
		if (isLastAttempt || checkThrowObstruction(throwLocation, randomThrow, m_minThrowTimeLimit)) {
			throwHeldBomb(randomThrow);
			break;
		}
	}
	return true;
}

void BotPlayer::digArea(float3 position)
{
	getScene()->m_mc->damageSphere(position, m_digRadius, 0.5f);
	Client::getInstance()->syncTerrainDestruction(position, m_digRadius, NetShared::TerrainDestructionCause::Pickaxe);
	usePickaxe();
}

void BotPlayer::jump()
{
	float3 velocity = getVelocity();
	velocity.y = m_jumpForce;
	setVelocity(velocity);
	m_movementState = MovementState::Air;

	setAnimation(NetShared::AnimationEvent::AnimationType::Jump, false);
	m_waitForAnimation = true;
}

void BotPlayer::setAnimation(NetShared::AnimationEvent::AnimationType anim, bool looping, float speed)
{
	if (m_waitForAnimation)
		return;
	if (m_animation != anim) {
		m_animation = anim;
		m_animated_character.setNextAnimation((int)anim, speed);
		//std::cout << "set anim " << anim << std::endl; // DEBUG
	}
	m_animated_character.setAnimationSpeed(speed);
	m_animated_character.setLooping(looping);
}

void BotPlayer::forceAnimation(NetShared::AnimationEvent::AnimationType anim, bool looping, float speed)
{
	if (m_animation != anim) {
		m_animation = anim;
		m_animated_character.setNextAnimation((int)anim, speed);
		//std::cout << "set anim " << anim << std::endl;
	}
	m_animated_character.setAnimationSpeed(speed);
	m_animated_character.setLooping(looping);
}

void BotPlayer::respawn()
{
	const std::vector<CaveCarver::StructurePoint>& points = getScene()->m_mc->getStructurePoints();
	float3 randomPoint = points[rand() % (int)points.size()].pos;
	setPosition(randomPoint);
	m_dead = false;
	m_sentRespawnMessage = false; // reset
	if (Client::getInstance()->m_gameState == ClientGameState::offline) {
		m_health = m_maxHealth;
		m_bagScore = 0;
	}
}

void BotPlayer::takeDamage(float damage)
{
	if (m_dead)
		return; // cant take damage when dead
	if (m_showDebugInfo)
		std::cout << "Took " << damage << "damage!" << std::endl;
	AudioController* ac = AudioController::getInstance();
	Scene* scene = getScene();
	// Take damage
	m_health = max(m_health - damage, 0.f);

	bool died = (m_health <= 0.f);
	if (died)
	{
		onDeath();
	}
	else
	{
		m_takeDamageSound.setPosition(getBodyPosition());
		m_takeDamageSound.play();
		setAnimation(NetShared::AnimationEvent::AnimationType::TakeDamage, false);
		m_waitForAnimation = true;

		triggerFlightOrFight();
	}

	//Create damage particles (should work in theory)
	std::shared_ptr<ParticleSystem> damageParticles = getScene()->createGameObject<ParticleSystem>();
	damageParticles->setPosition(this->getBodyPosition());
	damageParticles->loadPreset("playerDamage");
	damageParticles->burst();
	damageParticles->markForDeletion();
}

void BotPlayer::onDeath()
{
	m_dead = true;
	m_respawnTimer = m_respawnTime;
	// abort depositing
	m_depositEffect.setIfDepositing(false);
	m_depositLogic.reset();
	// play death sound
	m_deathSound.setPosition(getBodyPosition());
	m_deathSound.play();
	// play animation
	forceAnimation(NetShared::AnimationEvent::AnimationType::Die, false);
	m_waitForAnimation = true;

	// Spawn shards
	int score = Client::getInstance()->m_playerScoreInventory;

	for (size_t i = 0; i < 5; i++)
	{
		// spawn mineral shard
		Transformation shardTransform;
		shardTransform.setPosition(getPosition() + getForward() * 0.01f);
		shardTransform.lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
		shardTransform.setScale(float3(1.f) * 1.5f);
		std::shared_ptr<GameObject> object = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Shard, shardTransform.getPosition(), shardTransform.getRotation(), shardTransform.getScale());
		MineralShard* shardPtr = static_cast<MineralShard*>(object.get());
		std::string particleMeshName = Mineral::s_mineralParticles[rand() % Mineral::s_mineralParticles.size()];
		float3 color = Mineral::s_mineralColors[rand() % Mineral::s_mineralColors.size()];
		shardPtr->init(particleMeshName, color);
		float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		force.Normalize();
		force *= 2.f;
		shardPtr->addForce(force);
	}
	// create drop and loose bag score
	if (m_bagScore > 0)
	{
		if (Client::getInstance()->m_gameState == ClientGameState::offline) {
			m_bagScore = 0;
		}
		else {
			Client::getInstance()->createDrop(getClientId(), getBodyPosition(), m_bagScore / 2);
			Client::getInstance()->addScore(getClientId(), -m_bagScore / 2); // remove bag score
		}
	}
}

void BotPlayer::onShapeHit(const physx::PxControllerShapeHit& hit)
{
	// remove velocity force against normal
	float3 normal = Normalize(float3(hit.worldNormal.x, hit.worldNormal.y, hit.worldNormal.z));
	CharacterController::addForce(-normal * getVelocity().Dot(normal));

	// store information on collision
	m_collisionsOnMove = true; // collided in move
	m_latestCollisionNormal = normal;
}

void BotPlayer::onControllerHit(const physx::PxControllersHit& hit)
{
}

void BotPlayer::onObstacleHit(const physx::PxControllerObstacleHit& hit)
{
}

physx::PxControllerBehaviorFlags BotPlayer::getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags BotPlayer::getBehaviorFlags(const physx::PxController& controller)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags BotPlayer::getBehaviorFlags(const physx::PxObstacle& obstacle)
{
	return physx::PxControllerBehaviorFlags();
}

void BotPlayer::move(float3 dir, float dt, physx::PxControllerFilters filter)
{
	physx::PxVec3 disp(dir.x, dir.y, dir.z);

	m_collisionsOnMove = false; // reset
	const physx::PxU32 flags = m_characterController->move(disp, 0.0001f, dt, filter);	// filter properties is right now set to NULL. elapsedTime doesn't seem to do anything

	// Check landing
	bool flatGround = m_latestCollisionNormal.Dot(float3(0, 1, 0)) > m_slopeLimit; // is on flat ground
	bool collidedWithGround = (flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN || flags & physx::PxControllerCollisionFlag::eCOLLISION_SIDES);

	if (collidedWithGround && m_knockbackFrictionTimer <= 0.0f)
	{
		m_timeInAir = 0.f;
		if (flatGround) {
			m_movementState = MovementState::Ground;
			setVelocity(float3::Zero); // reset velocity
		}
		else {
			m_movementState = MovementState::Slope;
		}
	}
	else
	{
		m_movementState = MovementState::Air;
		m_timeInAir += (float)dt;
	}

	if (m_knockbackFrictionTimer > 0.0f)
		m_knockbackFrictionTimer -= dt;

	physx::PxExtendedVec3 characterPosition = m_characterController->getPosition();
	characterPosition.y -= m_capsuleOffset; // offset to bottom of capsule
	float3 newPosition((float)characterPosition.x, (float)characterPosition.y, (float)characterPosition.z);
	setPosition(newPosition);
}

std::vector<IPlayer*> BotPlayer::getEnemyPlayers() const
{
	std::vector<IPlayer*> players;
	const std::vector<std::shared_ptr<EnemyPlayer>>& enemyPlayers = *getScene()->getGameObjects<EnemyPlayer>();
	const std::vector<std::shared_ptr<BotPlayer>>& botPlayers = *getScene()->getGameObjects<BotPlayer>();
	players.reserve(enemyPlayers.size() + botPlayers.size() + 1);
	if (Client::getInstance()->m_playerColor != m_color) // if not same team
		players.push_back(getScene()->m_player.get());
	for (size_t i = 0; i < enemyPlayers.size(); i++) {
		if (enemyPlayers[i]->getColor() != m_color) // if not same team
			players.push_back(enemyPlayers[i].get());
	}
	for (size_t i = 0; i < botPlayers.size(); i++) {
		if (botPlayers[i].get() == this) // ignore self
			continue;
		if (botPlayers[i]->getColor() != m_color) // if not same team
			players.push_back(botPlayers[i].get());
	}
	return players;
}

IPlayer* BotPlayer::getIPlayer(InstanceID instanceId)
{
	Scene* scene = getScene();
	if (scene->getPlayer().getID() == instanceId)
		return scene->m_player.get();
	const std::vector<std::shared_ptr<EnemyPlayer>>& enemyPlayers = *getScene()->getGameObjects<EnemyPlayer>();
	for (size_t i = 0; i < enemyPlayers.size(); i++) {
		if (enemyPlayers[i]->getID() == instanceId)
			return enemyPlayers[i].get();
	}
	const std::vector<std::shared_ptr<BotPlayer>>& botPlayers = *getScene()->getGameObjects<BotPlayer>();
	for (size_t i = 0; i < botPlayers.size(); i++) {
		if (botPlayers[i]->getID() == instanceId)
			return botPlayers[i].get();
	}

	return nullptr; // didnt find player
}

bool BotPlayer::calcThrowToTarget(float3 sourcePosition, float3 targetPosition, float impulse, float3& velocity_out, float& time_out)
{
	// For calculations see, https://www.desmos.com/calculator/n8hrisx0p6 
	// Its difficult to interpret, sorry. It was a complicated issue.

	float3 startPos = sourcePosition;
	float3 endPos = targetPosition;
	float3 diff = endPos - startPos;
	float2 horDiff = float2(diff.x, diff.z);
	float2 P1 = float2(0, startPos.y);
	float2 P2 = float2(horDiff.Length(), endPos.y);
	float G = -9.82f;
	float F = impulse;
	if (F == 0.f || G == 0.f)
		return false; // invalid parameters

	auto PyEq = [&](float x) {
		return P1.y + sin(acos((P2.x - P1.x) / (F * x))) * F * x + G * (x * x) / 2;
	};
	auto PyEqSolver = [&](float minX, float maxX, float targetY, size_t iterations) {
		float midX = minX;
		for (size_t i = 0; i < iterations; i++)
		{
			midX = (minX + maxX) / 2;
			float y = PyEq(midX);
			if (y >= targetY)
				maxX = midX;
			else
				minX = midX;
		}
		return midX;
	};

	float PXD = P2.x - P1.x;
	float PXD2 = PXD * PXD;
	float F2 = F * F;
	float G2 = G * G;

	float startX = abs(PXD) / F;
	float endX = sqrt(PXD2 / F2 + F2 / G2);
	bool flipVelocity = false;
	if (PyEq(endX) < P2.y)
		return false; // target is too high up, no solution exists
	else if (PyEq(startX) > P2.y) {
		endX = -startX; // switch to other side of graph

		startX = endX;
		size_t counter = 0;
		while (PyEq(startX) > P2.y || counter <= 10) {
			startX *= 2;
			counter++;
		}
		if (counter > 10)
			return false; // failed to find solution
		flipVelocity = true;
	}

	size_t iterations = 10; // additional interations improves accuracy but is more expensive.
	float dt = PyEqSolver(startX, endX, P2.y, iterations); // solves which dt is required for throw
	float R = acos(PXD / (F * dt)); // calc throw rotation angle

	float2 planeVelocity = float2(cos(R), sin(R)) * F;

	float2 horDir = horDiff;
	horDir.Normalize();
	horDir *= planeVelocity.x;
	velocity_out.y = planeVelocity.y;
	velocity_out.x = horDir.x;
	velocity_out.z = horDir.y;
	time_out = dt;
	if (flipVelocity) { // is thrown backwards
		velocity_out *= -1;
		time_out *= -1;
	}

	return true;
}

bool BotPlayer::checkThrowObstruction(float3 position, float3 velocity, float collisionTime) const
{
	Scene* scene = getScene();

	//const float bombSphereRadius = 0.06f; // see attached physx collision sphere in Dynamite class.
	//const float checkRadius = bombSphereRadius + 0.05f; // Increase check radius with constant amount for safety reasons.
	const size_t steps = 15;
	float timeStepSize = collisionTime / (steps - 1);
	float3 G(0, -9.82f, 0);
	for (size_t i = 0; i < steps; i++)
	{
		float t = timeStepSize * i;
		float3 pos = position + velocity * t + G * t * t * 0.5f;
		float terrainVolumeNorm = scene->m_mc->getTerrainValue(pos);
		//float terrainVolumeNorm = scene->m_mc->getAvgNormTerrainValueInArea(pos, checkRadius);
		if (terrainVolumeNorm > 0.25f) {
			return false; // terrain is in the throw path.
		}
	}

	return true; // path is clear.
}

void BotPlayer::updateBombThrowAtTarget()
{
	m_bombThrow_hasPath = false; // reset every frame (sets to true if has clear path this update cycle)

	if (m_bombThrow_hasTarget) {
		float surroundingRadius = 0.45f; // radius around mole
		float surroundingVolume = getScene()->m_mc->getAvgNormTerrainValueInArea(getBodyPosition(), surroundingRadius);
		bool isInTightSpace = (surroundingVolume > 0.35f);

		bool isBombHeld = (m_heldBomb != nullptr);
		if (isBombHeld) {
			float timeUntilExplosion = m_heldBomb->getFuseTimer();
			float3 throwLocation = m_heldBomb->getPosition();
			float3 throwImpulse;
			float timeUntilCollision = 0.f;
			if (calcThrowToTarget(throwLocation, m_bombThrow_targetPosition, m_bombThrowStrength, throwImpulse, timeUntilCollision) && checkThrowObstruction(throwLocation, throwImpulse, timeUntilCollision)) {
				m_bombThrow_hasPath = true; // can throw at target but timing may be off. (note: will be set to false if thrown)
				if (timeUntilCollision >= m_maxThrowTimeLimit || (timeUntilCollision > m_minThrowTimeLimit && timeUntilExplosion <= timeUntilCollision)) {
					throwHeldBomb(throwImpulse);
				}
			}
			if (timeUntilExplosion <= m_minThrowTimeLimit) {
				// cant reach target!
				// need to discard bomb!
				discardHeldBomb();
			}
		}
		else if (mayUseBomb()) {
			float3 throwLocation = getBodyPosition();
			float3 throwImpulse;
			float timeUntilCollision = 0.f;
			if (!isInTightSpace && calcThrowToTarget(throwLocation, m_bombThrow_targetPosition, m_bombThrowStrength, throwImpulse, timeUntilCollision) && checkThrowObstruction(throwLocation, throwImpulse, timeUntilCollision)) {
				bool collisionTimeWithinLimits = (timeUntilCollision > m_minThrowTimeLimit && timeUntilCollision < m_maxThrowTimeLimit);
				if (collisionTimeWithinLimits) {
					cookBomb();
					m_bombThrow_hasPath = true;
				}
			}
		}
	}
	else {
		// dont have a target!
		// discard bomb if holding
		discardHeldBomb();
	}
}

ClientID BotPlayer::getClientId() const
{
	return m_clientId;
}

std::string BotPlayer::getName() const
{
	return m_name;
}

float3 BotPlayer::getColor() const
{
	return m_color;
}

void BotPlayer::giveBagScore(int amount)
{
	if (Client::getInstance()->m_gameState == ClientGameState::offline) {
		m_bagScore += amount;
	}
	else {
		Client::getInstance()->addScore(getClientId(), amount);
	}
}

bool BotPlayer::isDead() const
{
	return m_dead;
}

void BotPlayer::setPosition(float3 position)
{
	GameObject::setPosition(position);
	if (m_characterController != nullptr)
		m_characterController->setPosition(physx::PxExtendedVec3(position.x, position.y + m_capsuleOffset, position.z));
}

float3 BotPlayer::getBodyPosition() const
{
	return getFeetPosition() + float3(0, m_bodyCentreOffset, 0);
}

float3 BotPlayer::getFeetPosition() const
{
	return getPosition();
}

float3 BotPlayer::getHeadPosition() const
{
	return getFeetPosition() + float3(0, m_headCentreOffset, 0);
}

void BotPlayer::setTeammate(bool state)
{
	if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
	{
		m_isTeammate = true;
		m_animated_character.getOutline()->setColor(m_color);
		m_animated_character.getOutline()->setThickness(0.005f);
		m_animated_character.getOutline()->hideBehindDepth(false);
		m_animated_character.getOutline()->setFilledState(false);
	}
	else
	{
		m_isTeammate = state;
		m_animated_character.getOutline()->setColor(m_color);
		m_animated_character.getOutline()->setThickness(0.005f);
		m_animated_character.getOutline()->hideBehindDepth(!state);
		m_animated_character.getOutline()->setFilledState(false);
	}
}

bool BotPlayer::isTeammate() const
{
	return m_isTeammate;
}

DirectX::BoundingBox BotPlayer::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void BotPlayer::onInitilization()
{
	// initialize player state
	std::shared_ptr<GameObject> playerState = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_PlayerState);
	m_playerState = static_cast<PlayerState*>(playerState.get());
	m_playerState->initialize(m_clientId, this);

	// mineral deposit effect
	m_depositEffect.link(getScene());
	m_depositEffect.init();

	initMineralBagParticleSystem();

	// Physics
	m_characterController = Physics::get()->createCharacterController(this, this);
	m_characterController->getActor()->userData = nullptr;
	m_characterController->getActor()->setName("Bot");
	setPosition(getPosition()); // ensure character is in same position

	// Headlamp
	m_headlamp.setLightCookie(m_headlampLightCookie);
	m_headlamp.enableShadowMapping();
	m_headlamp.setVolymetricLight(true);

	// Mole
	m_animated_character.load("Mole.fbx");
	m_animated_character.setPlayerSpecificImplementation(false);
	m_animated_character.renderOutline(true);

	// Teammate
	bool isTeammate = (Client::getInstance()->m_teams && Client::getInstance()->m_playerColor == m_color);
	setTeammate(isTeammate);

	// Sounds
	m_takeDamageSound.setSound("squeak");
	m_deathSound.setSound("dogtoy");
	m_quickPickDigSound.setSound("ChainsawActive");
	m_quickPickDigSound.setCulling(false);
	m_quickPickIdleSound.setSound("ChainsawIdle");
	m_quickPickIdleSound.setCulling(false);
}

void BotPlayer::update(double dt)
{
	if (!isLinked())
		return;

	if (m_heldBomb && getScene()->getGameObject(m_heldBombInstanceId).get() == nullptr) {
		// held bomb was removed from scene
		m_heldBomb = nullptr;
		m_heldBombInstanceId = INSTANCE_ID_NULL;
	}

	if (m_dead) {
		m_respawnTimer = max(m_respawnTimer - (float)dt, 0.f);
		if (m_respawnTimer <= 0.f && !m_sentRespawnMessage) {
			if (Client::getInstance()->m_gameState == ClientGameState::offline) {
				respawn();
			}
			else {
				Client::getInstance()->respawn(getClientId()); // request respawn (will set back health to 100%)
				m_sentRespawnMessage = true;
			}
		}
	}
	else {
		if (m_botEnabled) {
			m_goalEvaluationTimer += (float)dt;
			if (m_goalEvaluationTimer > m_goalEvaluationInterval || m_state == BotState::Idle) {
				m_goalEvaluationTimer = 0.f;
				evaluateGoal();
			}
			updateState(dt);
			updatePathfinding(dt);
		}

		{ // handle pickaxe cooldown
			m_pickaxeTimer = max(m_pickaxeTimer - (float)dt, 0.f);
		}

		{ // handle bomb cooldown
			bool isBombHeld = (m_heldBomb != nullptr);
			if (!isBombHeld)
				m_bombCooldownTimer = max(m_bombCooldownTimer - (float)dt, 0.f); // decrease timer when not cooking bomb
			else {
				// set bomb position
				//float3 pos = getBodyPosition() + getForward() * 0.291f;
				float3 pos = getBodyPosition();
				m_heldBomb->setPosition(pos);
			}
		}

		// handle flight or fight
		if (m_flightOrFight_mode) {
			m_flightOrFight_timer = max(m_flightOrFight_timer - (float)dt, 0);
			if (m_flightOrFight_timer == 0.f) {
				m_flightOrFight_mode = false;
			}
		}

		// set looking direction
		float3 horizontalMovement = getVelocity() * float3(1, 0, 1);
		if (horizontalMovement.Length() > 0) {
			float3 desiredDir = Normalize(horizontalMovement);
			float3 currDir = Normalize(getForward() * float3(1, 0, 1));
			float3 interpolatedDir = currDir + (desiredDir - currDir) * (1.f - (float)pow(0.00001f, (float)dt));
			Transformation::lookTo(interpolatedDir);
		}

		// handle animation
		if (m_waitForAnimation && !m_animated_character.isOngoing())
			m_waitForAnimation = false; // done with animation
		if (!m_waitForAnimation) {
			bool isMoving = (getVelocity().Length() > 0);
			bool isPathfinding = (m_pathfinding_index != -1);
			bool isFalling = (m_movementState == MovementState::Air && m_timeInAir > 0.2f);
			if (isFalling) {
				setAnimation(NetShared::AnimationEvent::AnimationType::Falling, true);
			}
			else if (m_state == BotState::Idle && m_timeInState > 1.f) {
				setAnimation(NetShared::AnimationEvent::AnimationType::Dance, true);
			}
			else if (isPathfinding) {
				setAnimation(NetShared::AnimationEvent::AnimationType::Sprint, true);
			}
			else if (!isMoving) {
				setAnimation(NetShared::AnimationEvent::AnimationType::Idle, true);
			}
		}

		{ // update bomb throwing
			updateBombThrowAtTarget();
		}
	}

	// movement system
	{
		// gravity
		CharacterController::addForce(float3::Down * m_gravity * (float)dt); // apply gravity

		// movement
		physx::PxFilterData queryFilterData(FilterGroups::GROUP2 | FilterGroups::GROUP3, 0, 0, 0);
		physx::PxControllerFilters filters(&queryFilterData);
		float3 movement = getVelocity() * (float)dt;
		float3 preMoveVelocity = getVelocity();
		float3 preMovePosition = getPosition();
		BotPlayer::move(movement, (float)dt, filters);

		// handle stuck logic
		bool wantToMove = (m_botEnabled && !m_dead && m_pathfinding_index != -1);
		if (wantToMove) {
			float actualMovementDist = (getPosition() - preMovePosition).Length();
			m_stuckLogic_movement += actualMovementDist;
			m_stuckLogic_timer += (float)dt;
			if (m_stuckLogic_timer > m_stuckLogic_timeThreshold) {
				if (m_stuckLogic_movement < m_stuckLogic_minMoveThreshold) {
					// is stuck
					digArea(getBodyPosition());
					if (m_showDebugInfo)
						std::cout << "got stuck! digged area." << std::endl;
				}
				m_stuckLogic_movement = 0.f;
				m_stuckLogic_timer = 0.f;
			}
		}
		else {
			m_stuckLogic_movement = 0.f;
			m_stuckLogic_timer = 0.f;
		}
	}

	{ // Animation
		m_animated_character.setPosition(this->getPosition() + float3(0, m_centreToFeetOffset, 0));
		m_animated_character.update(dt);
		// Rotation and Head direction
		float3 euler = VectorToEulerAngles(getForward());
		float limitXRotation = 0.30f;
		euler.x = Clamp(euler.x, limitXRotation * -DirectX::XM_PI / 2, limitXRotation * DirectX::XM_PI / 2);
		if (abs(euler.x) > 0)
		{
			float4x4 mat = DirectX::SimpleMath::Matrix::CreateFromAxisAngle(float3(1.0f, 0.0f, 0.0f), -euler.x);
			m_animated_character.moveBone(1, mat);
		}
		m_animated_character.setYawPitchRoll(euler.y, 0, euler.z);
	}

	{ // Headlamp
		float4x4 headMatrix = m_animated_character.getBoneMatrix(4);
		float3 headPos = headMatrix.Translation();
		float4 dir = float4::Transform(float4(0, 0, 1, 0), headMatrix);
		m_headlamp.setPosition(headPos + (float3(dir) * 0.1f) + (this->getUp() * 0.04f));
		m_headlamp.setDirection(float3(dir));
	}

	{ // mineral bag
		int desiredMineralBagIndex = 0;
		if (m_bagScore > 49)
		{
			desiredMineralBagIndex = 2;
			m_mineralBagParticleSystem->setEmitingState(true); // start particle system

			float3 offset = float3::Transform(float3(0.f, 0.4f, -0.2f), m_animated_character.getMatrix());
			m_mineralBagParticleSystem->setPosition(offset);

			for (int i = 0; i < m_mineralBagParticleSystem->getCacheCount(); i++) // iterate caches
			{
				std::shared_ptr<ParticleCache> cache = m_mineralBagParticleSystem->getCache(i);
				if (cache.get())
				{
					ParticleDescription& desc = cache->getDescription();
					desc.velocityDirection = -m_animated_character.getForward() + m_animated_character.getUp() * 0.5f;
				}
			}
		}
		else if (m_bagScore > 14)
		{
			desiredMineralBagIndex = 1;
			m_mineralBagParticleSystem->setEmitingState(false); // end particle system
		}
		else
		{
			desiredMineralBagIndex = 0;
			m_mineralBagParticleSystem->setEmitingState(false);
		}
		// load correct mesh if need updating
		if (desiredMineralBagIndex != m_activeMineralBag)
		{
			m_meshMineralBag.load(m_mineralBagMeshNames[desiredMineralBagIndex]);
			m_activeMineralBag = desiredMineralBagIndex;
		}
	}

	{ // mineral deposit effect
		float3 depositEffectPos = float3(0, 0.5f, -0.25f); // local position
		depositEffectPos = float3::Transform(depositEffectPos, m_animated_character.getMatrix());
		m_depositEffect.setPosition(depositEffectPos);
		m_depositEffect.update(dt);
	}

	{ // network sync
		ClientInformation clientInfo;
		clientInfo.lobbyIndex = Client::getInstance()->m_lobbyId;
		clientInfo.clientId = getClientId();
		clientInfo.color = m_color;
		//clientInfo.gd = m_grappleData; // not implemented
		clientInfo.position = getHeadPosition();
		clientInfo.rotation = getRotation();
		clientInfo.animation.type = m_animation;
		clientInfo.animation.playerId = getClientId();
		clientInfo.animation.animationSpeed = m_animated_character.getAnimationSpeed();

		bool reliable = false;
		Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::PlayerData_UDP, clientInfo, reliable); // not reliable
	}

	if (!m_dead) { // check for mineral drop
		const std::vector<std::shared_ptr<MineralDrop>>* mineraldrop = getScene()->getGameObjects<MineralDrop>();
		for (int m = 0; m < mineraldrop->size(); m++)
		{
			float distanceToDrop = float3::Distance(mineraldrop->at(m)->getPosition(), this->getPosition());
			if (distanceToDrop <= 1 && !mineraldrop->at(m)->isMarkedForDeletion())
			{
				Client::getInstance()->removeDrop(getClientId(), mineraldrop->at(m)->getDropId());
				mineraldrop->at(m)->markForDeletion();
			}
		}
	}

	// Dead bodies shall not be sticky
	if (m_dead) {
		Taggable::attachTag(Taggable::Tag_NotSticky);
	}
	else {
		Taggable::removeTag(Taggable::Tag_NotSticky);
	}
}

void BotPlayer::imgui_properties()
{
	ImGui::Text(("Name: " + m_name).c_str());
	ImGui::Text("ClientId: %i", m_clientId);
	ImGui::Text("State: %i", m_state);
	ImGui::Text("Dead: %i", m_dead);
	ImGui::Text("Health: %i/%i", (int)m_health, (int)m_maxHealth);
	ImGui::Text("BagScore: %i", m_bagScore);
	ImGui::Text("BankScore: %i", m_bankScore);
	if (ImGui::TreeNode("Details")) {
		if (ImGui::Button("Go To Bot")) {
			// force player/camera to position
			Graphics::getInstance()->getActiveCamera().setPosition(getBodyPosition());
			getScene()->getPlayer().setPosition(getBodyPosition());
		}
		if (ImGui::Button("Change to idle"))
			changeState_idle();
		ImGui::Checkbox("Bot Enabled", &m_botEnabled);
		ImGui::Checkbox("Show Debug Info", &m_showDebugInfo);
		float3 position = getFeetPosition();
		ImGui::InputFloat3("Feet_Position", (float*)&position, 2, ImGuiInputTextFlags_ReadOnly);
		float3 velocity = getVelocity();
		ImGui::InputFloat3("Velocity", (float*)&velocity, 2, ImGuiInputTextFlags_ReadOnly);
		ImGui::Text("FightOrFlight Mode: %i", m_flightOrFight_mode);
		ImGui::Text("FightOrFlight Timer: %.1f", m_flightOrFight_timer);

		float distToTarget = -1;
		if (m_pathfinding_index != -1)
			distToTarget = (getPosition() - m_pathfinding_points[m_pathfinding_index]).Length();
		ImGui::Text("Dist Threshold: %.3f", m_pathfinding_pathingDistThreshold);
		ImGui::Text("Dist To Target: %.3f", distToTarget);
		ImGui::Text("Movement State: %i", (int)m_movementState);
		ImGui::Text("Path Index: %i", m_pathfinding_index);
		ImGui::Text("Path Request: %i", m_pathRequestId);
		ImGui::Checkbox("Pathing Enabled", &m_pathfinding_enabled);
		ImGui::InputFloat("DigAreaCheck_Dist", &m_digAreaCheck_dist);
		ImGui::InputFloat("DigAreaCheck_Rad", &m_digAreaCheck_radius);
		ImGui::InputFloat("DigAreaCheck_Threshold", &m_digAreaCheck_digThreshold);
		ImGui::Checkbox("ShowDigAreaCheck", &m_digAreaCheck_showSphere);

		ImGui::TreePop();
	}
}

void BotPlayer::updateFromEnemyData(const Enemy& data)
{
	if (isHost())
		return; // only host should run this
	// update health
	float healthDiff = data.health - m_health;
	if (healthDiff < 0)
		takeDamage(abs(healthDiff));

	// respawn logic
	if (m_dead && data.health > 0.f) {
		respawn();
		m_health = data.health;
	}

	// update bag/bank score
	m_bagScore = data.scoreInventory;
	m_bankScore = data.scoreBank;
}

GameObject* BotPlayer::getObject()
{
	return static_cast<GameObject*>(this);
}

float BotPlayer::getMaxHealth() const
{
	return m_maxHealth;
}

float BotPlayer::getHealth() const
{
	return m_health;
}

int BotPlayer::getBagScore() const
{
	return m_bagScore;
}

int BotPlayer::getBankScore() const
{
	return m_bankScore;
}

bool BotPlayer::isAlive() const
{
	return !m_dead;
}

void BotPlayer::dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback)
{
	if (Client::getInstance()->m_gameState == ClientGameState::offline)
		takeDamage(damage);
	else
		Client::getInstance()->dealDamageToPlayer(getClientId(), damage, sourceID, damageType, knockback);
}

BotPlayer::BotPlayer(ClientID clientId, std::string name, float3 color) :
	GameObject(Identifier::GetClassID<BotPlayer>(), PhysicsType::Kinematic),
	CharacterController(*this)
{
	m_clientId = clientId;
	m_name = name;
	m_color = color;
	m_animated_character.setColor(m_color);
	// Setup hitbox (used for sweeps when hitting with pickaxe)
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(0, FilterGroups::GROUP0, 0, 0);
	attachCapsule(float3(), DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(0, 0, DirectX::XM_PIDIV2), 0.1f, 0.15f, float3(0.5f, 0.5f, 0.6f), filterData, queryFilterData);
	setMass(10.0f);
	setActorName("BotPlayer");
	physicsActive(true);

	attach<BotKnockBackEvent>();
}
