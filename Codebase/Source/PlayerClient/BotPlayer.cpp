#include "pch.h"
#include "BotPlayer.h"
#include "Scene.h"
#include "IOHandler.h"
#include "PickaxeTool.h"
#include "ToolVisual.h"
#include "UIEvents.h"
#include "DepositStation.h"
#include "Mineral.h"
#include "MineralShard.h"
#include "MineralDrop.h"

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

void BotPlayer::onStateMachineTransition(StateMachineModeId from, StateMachineModeId to, StateMachineEvent event)
{
	const PlayerStateMachine::AnimationData& nextMode = StateMachine::getModeData(to);
	// Set animation
	m_animated_character.setNextAnimation(nextMode.m_animationType, nextMode.m_animationSpeed);

    // Sync animation transition event to clients
    m_playerState->syncAnimation((UINT64)event);
}

void BotPlayer::_draw(const float4x4& matrix)
{
	ToolVisual::drawStatic(MeleeToolType::Pickaxe, m_animated_character, m_playerState->getData().teamColor);

	Scene* scene = SceneItem::getScene();
	UINT renderingSpace = DrawableAnimation::RenderingSpace::WorldSpace;
	m_animated_character.setRenderingSpace(renderingSpace);

	m_animated_character.draw();
	//See PlayerAnimationsStateMachine.h for bone index reference
	m_eyeR.draw(m_animated_character.getBoneMatrix(24));
	m_eyeL.draw(m_animated_character.getBoneMatrix(21));
	m_hat.draw(m_animated_character.getBoneMatrix(13));

	static bool drawHeadlamp = true;
#if DEV_MODE
	if (IO::get()->keyPressed(DirectX::Keyboard::D8))
		drawHeadlamp = !drawHeadlamp;
#endif
	if (drawHeadlamp)
		m_headlamp.draw();
	if (isAlive()) {
		m_meshMineralBag.draw(m_animated_character.getBoneMatrix(75));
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
	else if (DepositOpenEvent::getEventID() == id)
	{
		const DepositOpenEvent* data = static_cast<const DepositOpenEvent*>(e);
		if (data->isOpen) {
			const int stationId = data->stationId;
			const std::vector<std::shared_ptr<DepositStation>>& stations = *getScene()->getGameObjects<DepositStation>();
			auto iter = std::find_if(stations.begin(), stations.end(), [=](const std::shared_ptr<DepositStation>& station) { return station->getStationId() == stationId; });
			if (iter != stations.end()) {
				const InstanceID stationInstanceId = (*iter)->getID();
				TargetValueModification* targetMod = getTargetModification(stationInstanceId);
				if (targetMod) {
					targetMod->scoreMultiplier = 1.f; // reset multiplier
				}
			}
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

	if (!m_flightOrFight_mode)
	{ // dont mine/deposit if in flight or fight mode
		{ // Evaluate - Mining mineral
			for (const auto& mineral : *scene->getGameObjects<Mineral>())
			{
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
			for (const auto& shard : *scene->getGameObjects<MineralShard>())
			{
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
			bool enoughToWin = (getBagScore() + getBankScore() > Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().pointsGoal);
			float bagScore = pow(scoreParam_bagFactor * float(getBagScore()), scoreParam_bagPower);
			const std::vector<std::shared_ptr<DepositStation>>* stations = scene->getGameObjects<DepositStation>();
			for (size_t i = 0; i < stations->size(); i++)
			{
				std::shared_ptr<DepositStation> station = stations->at(i);
				if (station->isOpen()) {
					TargetValueModification* targetModifier = getTargetModification(station->getID());
					float distToObj = (station->getPosition() - getPosition()).Length();
					float stationScore = scoreParam_stationDistFactor * pow(scoreParam_distExp, -distToObj); // negative exponential value (less score the further away it is)
					float score = bagScore * stationScore; // value of depositing is based on distance to station and is inreased with bag amount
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
		}

		{ // Evaluate - Picking up drop
			float bagScore = pow(scoreParam_bagFactor * float(getBagScore()), scoreParam_bagPower);
			const std::vector<std::shared_ptr<MineralDrop>>* drops = scene->getGameObjects<MineralDrop>();
			for (size_t i = 0; i < drops->size(); i++)
			{
				std::shared_ptr<MineralDrop> drop = drops->at(i);
				TargetValueModification* targetModifier = getTargetModification(drop->getID());
				float distToObj = (drop->getPosition() - getPosition()).Length();
				float dropScore = scoreParam_dropDistFactor * drop->getMineralCount() * pow(scoreParam_distExp, -distToObj); // negative exponential value (less score the further away it is)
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

		const auto& playerStates = *getScene()->getGameObjects<PlayerState>();
		for (auto playerState : playerStates)
		{
			if (!playerState->isInitialized())
				continue;

			if (Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().isTeams()) {
				const int botTeamIndex = m_playerState->getData().teamIndex;
				const int otherTeamIndex = playerState->getData().teamIndex;
				if (botTeamIndex >= 0 && otherTeamIndex >= 0 && botTeamIndex == otherTeamIndex)
					continue;
			}

			I_Player& player = *playerState;
			GameObject& playerObject = *playerState->getPlayerObject();
			if (playerObject.hasTag(Taggable::Tag_ExcludeAsTargetForBot))
				continue;
			const bool isLocalPlayer = (player.getClientId() == getClientId());
			if (!player.isAlive() || isLocalPlayer)
				continue;
			float distance = (playerObject.getPosition() - getBodyPosition()).Length();
			float botHealthNorm = getHealth() / getMaxHealth();
			int botBagScore = getBagScore();
			float enemyHealthNorm = player.getHealth() / player.getMaxHealth();
			int enemyBagScore = player.getBagScore();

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
				fightOption.targetInstanceId = playerObject.getID();
				evaluateOption(fightOption, goalOptions);
			}
			{ // evaluate flee option
				GoalOption fleeOption;
				fleeOption.state = BotState::FleePlayer;
				fleeOption.score = fleeScore;
				fleeOption.targetInstanceId = playerObject.getID();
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

		auto found = std::ranges::find_if(goalOptions,
			[randFactor](const auto& option) {return randFactor <= option.score; });
		if (found != goalOptions.end())
		{
			changeState(*found);
		}
	}
}

void BotPlayer::updateState(float dt)
{
	m_timeInState += dt;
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
				float3 rayTarget = target->getPosition() + target->getUp() * 0.2f; // check slightly above cart (raycast may hit terrain below cart otherwise)
				float3 rayDir = rayTarget - getHeadPosition();
				float rayDist = rayDir.Length();
				rayDir /= rayDist;
				float3 intersectPos, intersectNormal;
				if (mayUsePickaxe() && getScene()->m_mc->raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
					digArea(intersectPos);
				}
				else { // may deposit
					DepositStation* station = static_cast<DepositStation*>(target);
					bool contested = station->isContestedByOpponents();
					// handle deposit
					if (getBagScore() > 0 && station->getActive() && !contested) {
						isDepositing = true;
						m_depositEffect.setTarget(station->getPosition() + float3(0, 0.2f, 0));
						if (m_depositLogic.update(dt)) {
							// store mineral
							int count = 1;
							station->depositScore(count, m_clientId);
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
				float3 targetPosition = target->getPosition() + target->getUp() * 0.2f;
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
						// damage mineral and gain score
						mineral->takeDamage((float)m_pickaxeDamageToMineral, getClientId());

						// use pickaxe
						usePickaxe();
						bool mineralDepleted = (mineral->getRemainingShards() == 0);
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
		PlayerObject* playerObject = getPlayerObject(m_targetGoal.targetInstanceId);
		target = playerObject;
		if (playerObject == nullptr)
			changeState_idle();
		else if (!playerObject->isAlive()) // if is dead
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
					if (rayDist > 0.f) {
						rayDir /= rayDist;
						float3 intersectPos, intersectNormal;
						if (getScene()->m_mc->raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
							digArea(intersectPos);
						}
						else {
							// Hit Chance
							const float chanceToHit = (2.f / 3);
							const bool hitTarget = RandomFloat() < chanceToHit;
							if (hitTarget) {
								// damage player
								float3 knockback = targetPosition - getPosition();
								knockback.Normalize();
								playerObject->dealDamage(m_pickaxeDamage, getClientId(), NetShared::DamageType::Pickaxe, knockback * m_pickaxeKnockBackStrength);
							}
							// use pickaxe
							usePickaxe();
						}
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
		PlayerObject* playerObject = getPlayerObject(m_targetGoal.targetInstanceId);
		target = playerObject;
		if (playerObject == nullptr)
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
						playerObject->dealDamage(m_pickaxeDamage, getClientId(), NetShared::DamageType::Pickaxe, knockback * m_pickaxeKnockBackStrength);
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

void BotPlayer::updatePathfinding(float dt)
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
					m_pathfinding_stuckTimer += dt;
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
	return m_bombCooldownTimer == 0.f && !m_tutorialBot;
}

void BotPlayer::usePickaxe()
{
	m_pickaxeTimer = m_pickaxeInterval;

	{ // handle animation
		const PlayerStateMachine::Animation::Enum anim = PlayerStateMachine::Animation::Pickaxe_Mining;
		const float speed = 1.f / (25.f / 60);
		const RightArmAnimMode mode = RightArmAnimMode::Single;

		m_animated_character.setRightArmMode(mode);
		m_animated_character.setRightArmAnimation(anim, speed);
		// sync
		m_playerState->syncRightArmAnim(anim, speed, mode);

		// also drive state machine event for pickaxe mining
		StateMachine::triggerEvent(PlayerStateMachine::EventId::OnPickaxeMining);
		m_playerState->syncAnimation((UINT64)PlayerStateMachine::EventId::OnPickaxeMining);
	}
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

	// drive state machine event for bomb throw
	StateMachine::triggerEvent(PlayerStateMachine::EventId::OnBombThrowing);
	m_playerState->syncAnimation((UINT64)PlayerStateMachine::EventId::OnBombThrowing);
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
	// destroy terrain
	getScene()->m_mc->damageSphere_synced(position, m_digRadius, 0.5f, VoxelBitMask::FullExceptBedrock());

	// sound
	m_sound_terrainPickaxeHit.setPosition(position);
	m_sound_terrainPickaxeHit.play();

	{ // Particles
		std::shared_ptr<ParticleSystem> particleSystem = getScene()->createGameObject<ParticleSystem>();
		particleSystem->loadPreset("digging");
		particleSystem->markForDeletion();
		float3 sampledColor = getScene()->m_mc->sampleTerrainColor(position);
		float3 terrainHSV = rgb2hsv(sampledColor);
		if (particleSystem->getCacheCount() > 0) {
			std::vector<float3>& particleColors = particleSystem->getCache(0)->getDescription().colors;
			particleColors.clear();
			particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1)));
			particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1.2f)));
			particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 0.8f)));
			particleSystem->setPosition(position);
			particleSystem->burst();
		}
	}

	usePickaxe();
}

void BotPlayer::jump()
{
	float3 velocity = getVelocity();
	velocity.y = m_jumpForce;
	setVelocity(velocity);
	m_movementState = MovementState::Air;

	StateMachine::triggerEvent(PlayerStateMachine::EventId::OnJumping);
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
		StateMachine::triggerEvent(PlayerStateMachine::EventId::OnLanding); // spam to not get stuck in falling animation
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
		m_timeInAir += dt;
	}

	if (m_knockbackFrictionTimer > 0.0f)
		m_knockbackFrictionTimer -= dt;

	physx::PxExtendedVec3 characterPosition = m_characterController->getPosition();
	characterPosition.y -= m_capsuleOffset; // offset to bottom of capsule
	float3 newPosition((float)characterPosition.x, (float)characterPosition.y, (float)characterPosition.z);
	setPosition(newPosition);
}

PlayerObject* BotPlayer::getPlayerObject(InstanceID instanceId)
{
	const auto& players = getScene()->getECSEntitiesWithComponent<PlayerObject>();
	for (auto player : players)
	{
		if (player->getComponent<PlayerObject>()->getID() == instanceId) {
			return player->getComponent<PlayerObject>();
		}
	}
	return nullptr;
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

std::string BotPlayer::getName() const
{
	return wstr2str(m_playerState->getData().name);
}

float3 BotPlayer::getColor() const
{
	return m_playerState->getData().teamColor;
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
	m_isTeammate = state;
	m_animated_character.getOutline()->setColor(m_playerState->getData().teamColor);
	m_animated_character.getOutline()->setThickness(0.005f);
	m_animated_character.getOutline()->hideBehindDepth(!state && !m_tutorialBot);
	m_animated_character.getOutline()->setFilledState(false);
	m_hat.getOutline()->setColor(m_playerState->getData().teamColor);
	m_hat.getOutline()->setThickness(0.005f);
	m_hat.getOutline()->hideBehindDepth(!state);
	m_hat.getOutline()->setFilledState(false);
	m_meshMineralBag.getOutline()->setColor(m_playerState->getData().teamColor);
	m_meshMineralBag.getOutline()->setThickness(0.005f);
	m_meshMineralBag.getOutline()->hideBehindDepth(!state);
	m_meshMineralBag.getOutline()->setFilledState(false);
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
	{
		// Setup Player State
		PlayerData data;
		data.clientId = m_clientId;
		data.name = m_playerInfo.m_name;
		data.teamIndex = m_playerInfo.m_teamIndex;
		data.teamColor = TeamVariables::getTeamColor(m_playerInfo.m_playerColor).getRGB();
		data.maxHealth = 100.f;
		data.health = 100.f;
		data.scoreBank = 0;
		data.scoreBag = 0;

		std::shared_ptr<GameObject> playerState = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_PlayerState);
		m_playerState = static_cast<PlayerState*>(playerState.get());
		m_playerState->initialize(data, this);
		I_PlayerForwarder::setPlayerInterface(m_playerState);
	}
	const PlayerData& playerData = I_PlayerForwarder::getPlayerData();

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
	m_eyeR.load("Mole_Eyes_Normal_R.fbx");
	m_eyeL.load("Mole_Eyes_Normal_L.fbx");
	m_hat.load(hatModelNames[(int)playerData.loadoutInfo.m_hatType]);
	m_animated_character.renderOutline(true);
	m_hat.renderOutline(true);
	m_meshMineralBag.renderOutline(true);

	// Teammate
	bool isTeammate = false;
	LobbyPlayerInfo localPlayerInfo;
	if (Network::getInstance()->getLobbyManager().getLobby().getLobbyPlayer(Network::getInstance()->getSteamId(), localPlayerInfo))
		isTeammate = (m_playerState->getData().teamIndex == localPlayerInfo.m_teamIndex);
	setTeammate(isTeammate);

	// Sounds
	m_takeDamageSound.setSound("takeDamage");
	m_hitSound.setSound("moleHit");
	m_deathSound.setSound("death");
	m_sound_terrainPickaxeHit.setSound("hitRock");
}

void BotPlayer::_update(float dt)
{
	if (!isLinked())
		return;

	if (m_heldBomb && getScene()->getGameObject(m_heldBombInstanceId).get() == nullptr) {
		// held bomb was removed from scene
		m_heldBomb = nullptr;
		m_heldBombInstanceId = INSTANCE_ID_NULL;
	}

	if (isAlive()) {
		if (m_botEnabled) {
			m_goalEvaluationTimer += dt;
			if (m_goalEvaluationTimer > m_goalEvaluationInterval || m_state == BotState::Idle) {
				m_goalEvaluationTimer = 0.f;
				evaluateGoal();
			}
			updateState(dt);
			updatePathfinding(dt);
		}

		{ // handle pickaxe cooldown
			m_pickaxeTimer = max(m_pickaxeTimer - dt, 0.f);
		}

		{ // handle bomb cooldown
			bool isBombHeld = (m_heldBomb != nullptr);
			if (!isBombHeld)
				m_bombCooldownTimer = max(m_bombCooldownTimer - dt, 0.f); // decrease timer when not cooking bomb
			else {
				// set bomb position
				//float3 pos = getBodyPosition() + getForward() * 0.291f;
				float3 pos = getBodyPosition();
				m_heldBomb->setPosition(pos);
			}
		}

		// handle flight or fight
		if (m_flightOrFight_mode) {
			m_flightOrFight_timer = max(m_flightOrFight_timer - dt, 0);
			if (m_flightOrFight_timer == 0.f) {
				m_flightOrFight_mode = false;
			}
		}

		// set looking direction
		float3 horizontalMovement = getVelocity() * float3(1, 0, 1);
		if (horizontalMovement.Length() > 0) {
			float3 desiredDir = Normalize(horizontalMovement);
			float3 currDir = Normalize(getForward() * float3(1, 0, 1));
			float3 interpolatedDir = currDir + (desiredDir - currDir) * (1.f - (float)pow(0.00001f, dt));
			Transformation::lookTo(interpolatedDir);
		}

		{ // handle animation
			PlayerStateMachine::AnimationStateMachine::updatePlayerAnimationStateMachine(m_animated_character.isOngoing());
			bool isMoving = (getVelocity().Length() > 0);
			bool isPathfinding = (m_pathfinding_index != -1);
			bool isFalling = (m_movementState == MovementState::Air && m_timeInAir > 0.2f);
			if (isFalling) {
				StateMachine::triggerEvent(PlayerStateMachine::EventId::OnFalling);
			}
			else if (m_state == BotState::Idle && m_timeInState > 1.f) {
				StateMachine::triggerEvent(PlayerStateMachine::EventId::OnEmote0); // dance emote
			}
			else if (isPathfinding) {
				StateMachine::triggerEvent(PlayerStateMachine::EventId::FullMovement);
			}
			else if (!isMoving) {
				StateMachine::triggerEvent(PlayerStateMachine::EventId::NoMovement);
			}
		}

		{ // update bomb throwing
			updateBombThrowAtTarget();
		}
	}

	// movement system
	{
		// gravity
		CharacterController::addForce(float3::Down * m_gravity * dt); // apply gravity

		// movement
		physx::PxFilterData queryFilterData(FilterGroups::GROUP2 | FilterGroups::GROUP3, 0, 0, 0);
		physx::PxControllerFilters filters(&queryFilterData);
		float3 movement = getVelocity() * dt;
		float3 preMoveVelocity = getVelocity();
		float3 preMovePosition = getPosition();
		BotPlayer::move(movement, dt, filters);

		// handle stuck logic
		bool wantToMove = (m_botEnabled && isAlive() && m_pathfinding_index != -1);
		if (wantToMove) {
			float actualMovementDist = (getPosition() - preMovePosition).Length();
			m_stuckLogic_movement += actualMovementDist;
			m_stuckLogic_timer += dt;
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
		float4x4 headMatrix = m_animated_character.getBoneMatrix(13);
		float3 headPos = headMatrix.Translation();
		float4 dir = float4::Transform(float4(0, 0, 1, 0), headMatrix);
		m_headlamp.setPosition(headPos + (float3(dir) * 0.1f) + (this->getUp() * 0.04f));
		m_headlamp.setDirection(float3(dir));
	}

	{ // mineral bag
		int desiredMineralBagIndex = 0;
		if (getBagScore() > 49)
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
		else if (getBagScore() > 14)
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
			//m_meshMineralBag.load(m_mineralBagMeshNames[desiredMineralBagIndex]);
			m_meshMineralBag.load("bag.fbx");
			m_activeMineralBag = desiredMineralBagIndex;
		}
	}

	{ // mineral deposit effect
		float3 depositEffectPos = float3(0, 0.5f, -0.25f); // local position
		depositEffectPos = float3::Transform(depositEffectPos, m_animated_character.getMatrix());
		m_depositEffect.setPosition(depositEffectPos);
		m_depositEffect.update(dt);

		// Sync
		if (m_previousDepositState != m_depositEffect.isDepositing()) {
			m_previousDepositState = m_depositEffect.isDepositing();
			if (m_playerState) {
				// Note: Ensure not to spam call every frame
				m_playerState->syncDepositEffect(m_depositEffect.isDepositing(), m_depositEffect.getTarget());
			}
		}
	}

	// Sync enemy
	if (m_playerState) {
		UpdateEnemyData data;
		data.position = getFeetPosition();
		data.rotation = getRotation();
		data.direction = float3(0, 0, 1);
		data.activeTool = NetShared::ActiveWeaponTool::MeleeTool;
		m_playerState->updateEnemy(data);
	}

	// Dead bodies shall not be sticky
	if (!isAlive()) {
		Taggable::attachTag(Taggable::Tag_NotSticky);
	}
	else {
		Taggable::removeTag(Taggable::Tag_NotSticky);
	}
}

void BotPlayer::imgui_properties()
{
	const PlayerData& playerData = m_playerState->getData();
	ImGui::Text(("Name: " + wstr2str(playerData.name)).c_str());
	ImGui::Text("ClientId: %i", playerData.clientId);
	ImGui::Text("State: %i", m_state);
	ImGui::Text("Dead: %i", !isAlive());
	ImGui::Text("Health: %i/%i", (int)getHealth(), (int)getMaxHealth());
	ImGui::Text("BagScore: %i", getBagScore());
	ImGui::Text("BankScore: %i", getBankScore());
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
		if (ImGui::TreeNode("Target Modification List")) {
			for (const BotPlayer::TargetValueModification& mod : m_targetModifications)
			{
				ImGui::Text("Id: %i, Modifier: %f", mod.id, mod.scoreMultiplier);
			}
			ImGui::TreePop();
		}

		ImGui::TreePop();
	}
}

void BotPlayer::onHealthChanged(float previousHealth)
{
	float damage = previousHealth - getHealth();
	if (damage > 0) { // on damage
		if (m_showDebugInfo)
			std::cout << "Took " << damage << "damage!" << std::endl;
		AudioController* ac = AudioController::getInstance();
		Scene* scene = getScene();

		if (isAlive())
		{
			m_takeDamageSound.setPosition(getBodyPosition());
			m_takeDamageSound.play();
			m_hitSound.setPosition(getPosition());
			m_hitSound.play();
			StateMachine::triggerEvent(PlayerStateMachine::EventId::OnDamage);

			triggerFlightOrFight();
		}

		//Create damage particles (should work in theory)
		std::shared_ptr<ParticleSystem> damageParticles = getScene()->createGameObject<ParticleSystem>();
		damageParticles->setPosition(this->getBodyPosition());
		damageParticles->loadPreset("playerDamage");
		damageParticles->burst();
		damageParticles->markForDeletion();
	}
	else { // on healing
		// do nothing
	}
}

void BotPlayer::onDeath()
{
	physicsActive(false);
	// abort depositing
	m_depositEffect.setIfDepositing(false);
	m_depositLogic.reset();
	// play death sound
	m_deathSound.setPosition(getBodyPosition());
	m_deathSound.play();
	// play animation
	StateMachine::triggerEvent(PlayerStateMachine::EventId::OnDeath);

	// Spawn shards
	const size_t shardsOnDeath = 5;
	for (size_t i = 0; i < shardsOnDeath; i++)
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
}

void BotPlayer::onRespawn(float3 position)
{
	physicsActive(true);

	setPosition(position);

	StateMachine::triggerEvent(PlayerStateMachine::EventId::OnRespawn);
}

void BotPlayer::onKnockback(float3 knockback)
{
	CharacterController::addForce(knockback);
	m_knockbackFrictionTimer = m_knockbackNoFrictionTime;

	float3 starDirection = knockback;
	starDirection.y = 0.0f;
	starDirection.Normalize();
	starDirection.y = sqrtf(2.0f);

	float theta = -DirectX::XM_PI / 3.5f;
	starDirection.x = starDirection.x * cosf(theta) - starDirection.z * sinf(theta);
	starDirection.z = starDirection.x * sinf(theta) + starDirection.z * cosf(theta);

	std::shared_ptr<ParticleSystem> starParticles = getScene()->createGameObject<ParticleSystem>();
	starParticles->setPosition(this->getPosition() + float3(0.0f, 0.1f, 0.0f));
	starParticles->lookTo(starDirection);
	starParticles->loadPreset("stars");
	starParticles->burst();
	starParticles->markForDeletion();
}

BotPlayer::BotPlayer(const LobbyPlayerInfo& playerInfo, ClientID clientId) :
	PlayerObject(Identifier::GetClassID<BotPlayer>(), PhysicsType::Kinematic),
	CharacterController(*static_cast<GameObject*>(this))
{
	m_clientId = clientId;
	m_playerInfo = playerInfo;

	m_animated_character.setColor(TeamVariables::getTeamColor(m_playerInfo.m_playerColor).getRGB());
	// Setup hitbox (used for sweeps when hitting with pickaxe)
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(0, FilterGroups::GROUP0, 0, 0);
	attachCapsule(float3(), DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(0, 0, DirectX::XM_PIDIV2), 0.1f, 0.15f, float3(0.5f, 0.5f, 0.6f), filterData, queryFilterData);
	setMass(10.0f);
	setActorName("BotPlayer");
	physicsActive(true);

	attach<BotKnockBackEvent>();
	attach<DepositOpenEvent>();

	Taggable::attachTag(Taggable::Tag_ExcludeAsTargetForLarry);

	if (Network::getInstance()->getLobbyManager().getType() == LobbyMatchType::Tutorial)
	{
		m_tutorialBot = true;
		m_pickaxeDamage = 5.f;
	}
}
