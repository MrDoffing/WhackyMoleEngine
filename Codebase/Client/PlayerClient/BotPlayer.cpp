#include "pch.h"
#include "BotPlayer.h"
#include "Scene.h"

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
	if (scene->m_mc->isScannerActive() && scene->m_player.isPowerupActive(PowerupType::EnemyOnScanner) && !m_isTeammate)
		renderingSpace |= DrawableAnimation::RenderingSpace::ScanningSpace;
	m_animated_character.setRenderingSpace(renderingSpace);

	if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
		m_animated_character.getOutline()->setColor(m_color);
	else
		m_animated_character.getOutline()->setColor(m_isTeammate ? m_teammateOutlineColor : m_color);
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
			if (m_targetGoal.target.get())
				targetPos = m_targetGoal.target->getPosition();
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
}

void BotPlayer::calcPath(float3 endPosition)
{
	if (m_pathRequestId != 0)
		getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
	float3 startPosition = getPosition();
	if (m_pathfinding_points.size() > 0)
		startPosition = m_pathfinding_points.back();
	m_pathRequestId = getScene()->m_pathfindingManager.pushPathRequest(startPosition, endPosition, m_pathfindingParams);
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
	const float scoreParam_bagFactor = 0.6f; // bag score multiplier (before power)
	const float scoreParam_bagPower = 1.2f; // bag^x, non linear bag value
	const float scoreParam_distExp = 1.5f; // x^distToTarget, increasing distance have decreasing value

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
			option.target = mineral;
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
				option.target = shard;
				evaluateOption(option, goalOptions);
			}
		}
	}

	{ // Evaluate - Depositing at station
		float bagScore = pow(scoreParam_bagFactor * float(m_bagScore), scoreParam_bagPower);
		const std::vector<std::shared_ptr<DepositStation>>* stations = scene->getGameObjects<DepositStation>();
		for (size_t i = 0; i < stations->size(); i++)
		{
			std::shared_ptr<DepositStation> station = stations->at(i);
			TargetValueModification* targetModifier = getTargetModification(station->getID());
			float distToObj = (station->getPosition() - getPosition()).Length();
			float stationScore = scoreParam_stationDistFactor * pow(scoreParam_distExp, -distToObj); // negative exponential value (less score the further away it is)
			float score = bagScore * stationScore; // value of depositing is based on distance to station and is inreased with bag amount
			if (targetModifier)
				score *= targetModifier->scoreMultiplier;

			GoalOption option;
			option.state = BotState::SearchingDepositStation;
			option.score = score;
			option.target = station;
			evaluateOption(option, goalOptions);
		}
	}

	/* Choose Goal Option */
	bool currentGoalIsInOptions = false;
	for (const GoalOption& option : goalOptions) {
		if (m_targetGoal.state == option.state && m_targetGoal.target == option.target)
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
	std::shared_ptr<GameObject> target = m_targetGoal.target;
	bool targetExists = (target.get() && !target->isMarkedForDeletion() && target->isLinked());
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
					DepositStation* station = static_cast<DepositStation*>(target.get());
					// handle deposit
					if (m_bagScore > 0) {
						isDepositing = true;
						m_depositEffect.setTarget(station->getPosition() + float3(0, 0.2f, 0));
						if (m_depositLogic.update(dt)) {
							// store mineral
							int count = 1;
							station->storeMinerals(count);
							m_bankScore += count;
							m_bagScore -= count;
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

			float distToTarget = (target->getPosition() - getBodyPosition()).Length();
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
						Mineral* mineral = static_cast<Mineral*>(target.get());
						// calc score gained
						int shardPre = mineral->getRemainingShards();
						mineral->takeDamage(m_pickaxeDamageToMineral);
						int shardPost = mineral->getRemainingShards();
						int score = shardPre - shardPost;
						m_bagScore += score;
						// use pickaxe
						usePickaxe();
						bool mineralDepleted = (shardPost == 0);
						if (mineralDepleted) {
							changeState_idle();
						}
					}
				}
			}
			else if (m_pathfinding_index == -1 && m_pathRequestId == 0) {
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
					m_velocity = horizontalDirection * m_movementSpeed;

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
							float speedInDir = m_velocity.Dot(desiredDirection);
							float3 flatVelocity = m_velocity - speedInDir * desiredDirection;
							if (speedInDir < m_movementSpeed)
							{
								float speedDiff = m_movementSpeed - speedInDir;
								float newSpeed = speedInDir + speedDiff * (1 - (float)pow(m_inAirAcceleration, dt));
								m_velocity = flatVelocity + newSpeed * desiredDirection;
							}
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
}

void BotPlayer::changeState_idle() {
	GoalOption goal;
	goal.state = BotState::Idle;
	changeState(goal);
}

void BotPlayer::failedState()
{
	std::shared_ptr<GameObject> target = m_targetGoal.target;
	if (target.get()) {
		TargetValueModification* targetMod = getTargetModification(target->getID());
		if (targetMod) {
			targetMod->scoreMultiplier *= 0.5f;
		}
		else {
			TargetValueModification newModifier;
			newModifier.id = target->getID();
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

bool BotPlayer::mayUsePickaxe() const
{
	return m_pickaxeTimer == 0.f;
}

void BotPlayer::usePickaxe()
{
	m_pickaxeTimer = m_pickaxeInterval;
	setAnimation(NetShared::AnimationEvent::AnimationType::Dig, false, 3.2f);
	m_waitForAnimation = true;
}

void BotPlayer::digArea(float3 position)
{
	getScene()->m_mc->damageSphere(position, m_digRadius, 1.f);
	usePickaxe();
}

void BotPlayer::jump()
{
	m_velocity.y = m_jumpForce;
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
		std::cout << "set anim " << anim << std::endl; // DEBUG
	}
	m_animated_character.setAnimationSpeed(speed);
	m_animated_character.setLooping(looping);
}

void BotPlayer::forceAnimation(NetShared::AnimationEvent::AnimationType anim, bool looping, float speed)
{
	if (m_animation != anim) {
		m_animation = anim;
		m_animated_character.setNextAnimation((int)anim, speed);
		std::cout << "set anim " << anim << std::endl;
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
	m_health = m_maxHealth;
}

void BotPlayer::onDeath()
{
	m_dead = true;
	m_respawnTimer = m_respawnTime;
	// reset inv
	m_bagScore = 0;
	// abort depositing
	m_depositEffect.setIfDepositing(false);
	m_depositLogic.reset();
	// play death sound
	m_deathSound.setPosition(getBodyPosition());
	m_deathSound.play();
	// play animation
	forceAnimation(NetShared::AnimationEvent::AnimationType::Die, false);
	m_waitForAnimation = true;
}

void BotPlayer::onShapeHit(const physx::PxControllerShapeHit& hit)
{
	// remove velocity force against normal
	float3 normal = Normalize(float3(hit.worldNormal.x, hit.worldNormal.y, hit.worldNormal.z));
	m_velocity -= normal * m_velocity.Dot(normal);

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

	if (collidedWithGround)
	{
		m_timeInAir = 0.f;
		if (flatGround) {
			m_movementState = MovementState::Ground;
			m_velocity *= 0;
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

	physx::PxExtendedVec3 characterPosition = m_characterController->getPosition();
	characterPosition.y -= m_capsuleOffset; // offset to bottom of capsule
	float3 newPosition((float)characterPosition.x, (float)characterPosition.y, (float)characterPosition.z);
	setPosition(newPosition);
}

void BotPlayer::giveShardScore(int amount)
{
	m_bagScore += amount;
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
	}

	//Create damage particles (should work in theory)
	std::shared_ptr<ParticleSystem> damageParticles = getScene()->createGameObject<ParticleSystem>();
	damageParticles->setPosition(this->getBodyPosition());
	damageParticles->loadPreset("playerDamage");
	damageParticles->burst();
	damageParticles->markForDeletion();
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
		m_animated_character.getOutline()->setColor(state ? m_teammateOutlineColor : m_color);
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
	m_headlamp.setShadowMapping();
	m_headlamp.setVolymetricLight(true);

	// Mole
	m_animated_character.load("Mole.fbx");
	m_animated_character.setPlayerSpecificImplementation(false);
	m_animated_character.renderOutline(true);

	// Teammate
	bool isTeammate = (Client::getInstance()->m_teams && Client::getInstance()->m_playerColor == m_color);
	setTeammate(isTeammate);

	// Sounds
	m_takeDamageSound.createSound("squeak");
	m_deathSound.createSound("dogtoy");
	m_quickPickDigSound.createSound("ChainsawActive");
	m_quickPickIdleSound.createSound("ChainsawIdle");
}

void BotPlayer::update(double dt)
{
	if (!isLinked())
		return;

	if (m_dead) {
		m_respawnTimer = max(m_respawnTimer - (float)dt, 0.f);
		if (m_respawnTimer <= 0.f) {
			respawn();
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
			m_pickaxeTimer = max(m_pickaxeTimer - (float)dt, 0);
		}

		// set looking direction
		float3 horizontalMovement = m_velocity * float3(1, 0, 1);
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
			bool isMoving = (m_velocity.Length() > 0);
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
	}

	if (ImGui::Begin("Mole Bot")) {
		imgui_properties();
	}
	ImGui::End();

	// movement system
	{
		// gravity
		m_velocity += float3::Down * m_gravity * (float)dt; // apply gravity

		// movement
		physx::PxFilterData queryFilterData(FilterGroups::GROUP2 | FilterGroups::GROUP3, 0, 0, 0);
		physx::PxControllerFilters filters(&queryFilterData);
		float3 movement = m_velocity * (float)dt;
		float3 preMoveVelocity = m_velocity;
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
}

void BotPlayer::imgui_properties()
{
	float3 position = getFeetPosition();
	if (ImGui::Button("Change to idle"))
		changeState_idle();
	ImGui::Checkbox("Bot Enabled", &m_botEnabled);
	ImGui::Text("Dead: %i", m_dead);
	ImGui::Checkbox("Show Debug Info", &m_showDebugInfo);
	ImGui::Text("State: %i", m_state);
	ImGui::InputFloat3("Feet_Position", (float*)&position, 2, ImGuiInputTextFlags_ReadOnly);
	ImGui::InputFloat3("Velocity", (float*)&m_velocity, 2, ImGuiInputTextFlags_ReadOnly);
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
	ImGui::Text("BagScore: %i", m_bagScore);
	ImGui::Text("BankScore: %i", m_bankScore);
	//ImGui::InputFloat("Feet Offset", &m_centreToFeetOffset);
	//ImGui::InputFloat("Body Centre Offset", &m_bodyCentreOffset);
}

BotPlayer::BotPlayer() : GameObject(Identifier::GetClassID<BotPlayer>(), PhysicsType::Dynamic)
{
	// Setup hitbox (used for sweeps when hitting with pickaxe)
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(0, FilterGroups::GROUP0, 0, 0);
	attachCapsule(float3(), DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(0, 0, DirectX::XM_PIDIV2), 0.1f, 0.15f, float3(0.5f, 0.5f, 0.6f), filterData, queryFilterData);
	setMass(10.0f);
	setActorName("BotPlayer");
	physicsActive(false);
}
