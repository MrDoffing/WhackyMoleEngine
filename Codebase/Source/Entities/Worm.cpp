#include "pch.h"
#include "Scene.h"
#include "Worm.h"
#include "Mineral.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Profiler.h"
#include "ParticleSystem.h"

void Worm::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_wormPieceCount; i++)
		m_wormPieces[i]->draw();

	// show pathfinding (DEBUGGING)
	//for (size_t i = 0; i < m_pathfinding_active.size(); i++)
	//	Graphics::getInstance()->debugDraw_model("cube.fbx", m_pathfinding_active[i], DirectX::SimpleMath::Quaternion(), float3(0.07f), float3(1, 1, 0));

	// show head trail (DEBUGGING)
	//for (size_t i = 0; i < m_transformHistory.size(); i++)
	//{
	//	Graphics::getInstance()->debugDraw_model("cube.fbx", m_transformHistory[i].getPosition(), m_transformHistory[i].getRotation(), float3(0.15f), float3(1, 1, 0));
	//}
}

void Worm::onInitilization()
{
	setupWormParts(m_wormPieceStartCount);
	setSpeed(WormState::Idle);

	m_sound_bugHiss.setSound("LarryHiss");
	m_sound_bugHissEnd.setSound("LarryHissEnd");
	m_sound_bugInflate.setSound("LarryInflate");
	m_sound_bugPop.setSound("LarryPop");
	m_sound_bugEating.setSound("LarryEating");
	m_sound_bugAttack.setSound("LarryAttackHit");
	m_sound_bugDig.setSound("LarryDig");
	m_sound_bugTakeDamage.setSound("LarryTakeDamage");
	m_sound_bugWalking.setSound("LarryWalking");
	m_sound_bugWalkingAngry.setSound("LarryWalkingAngry");
}

void Worm::onDeath()
{
	if (isHost()) {
		// Spawn new small worm
		while (true)
		{
			float3 rPos = RandomFloat3() * getScene()->m_mc->getScale();
			float3 rDir = RandomFloat3(-1, 1);
			rDir.Normalize();
			float distance = 100;
			float3 intersectionPosition, intersectionNormal;
			if (getScene()->m_mc->raycast(rPos, rDir, distance, intersectionPosition, intersectionNormal))
			{
				float3 forward = intersectionNormal.Cross(float3::Up);
				forward.Normalize();
				float3 left = intersectionNormal.Cross(forward);
				left.Normalize();
				float4x4 rotMat = float4x4(left, intersectionNormal, forward);
				DirectX::SimpleMath::Quaternion rotation = DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotMat);
				rotation = rotation * DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(intersectionNormal, RandomFloat(0, DirectX::XM_2PI));

				getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Worm, intersectionPosition, rotation);
				break;
			}
		}

		// Spawn shards
		size_t shardsToSpawn = m_mineralCount;
		for (size_t i = 0; i < shardsToSpawn; i++)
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

	// delete object
	markForDeletion();

	// play death sound (pop)
	m_sound_bugWalking.stop();
	m_sound_bugWalkingAngry.stop();
	m_sound_bugInflate.stop();
	m_sound_bugPop.setPosition(m_armaturePoints[0].getPosition());
	m_sound_bugPop.play();

	// spawn particles
	for (size_t i = 0; i < m_wormPieces.size(); i++)
	{
		Transformation transform;
		std::string meshName;
		if (i == 0)
		{
			transform = static_cast<HeadPiece*>(m_wormPieces[i].get())->mesh;
			meshName = "bugHead.fbx";
		}
		else if (i == m_wormPieces.size() - 1)
		{
			transform = static_cast<TailPiece*>(m_wormPieces[i].get())->mesh;
			meshName = "bugTail.fbx";
		}
		else
		{
			transform = static_cast<BodyPiece*>(m_wormPieces[i].get())->mesh;
			meshName = "bugBody.fbx";
		}

		std::shared_ptr<ParticleSystem> particles = getScene()->createGameObject<ParticleSystem>();
		particles->setPosition(transform.getPosition());
		particles->setRotation(transform.getRotation());
		particles->setScale(transform.getScale());
		particles->loadPreset("BugDeath");
		std::shared_ptr<ParticleCache> cache = particles->getCache(0);
		cache->getDescription().meshShape.load(meshName);
		particles->burst();
		particles->markForDeletion(); // del when done
	}
}

void Worm::onEat()
{
	// play eating animation
	static_cast<HeadPiece*>(m_wormPieces[0].get())->mesh.setAnimation((size_t)HeadPiece::BugAnimation::Eating, 1);
	// play eat sound
	m_sound_bugEating.setPosition(m_armaturePoints[0].getPosition());
	m_sound_bugEating.play();
	// handle message
	if (isHost())
	{
		// send eat message
		createInternalMessage(WormMessage::WM_Eat, NetworkMessageDestination::Clients).send();

		// request to eat shard
		if (m_targetShard.get()) {
			ObjectMessage msg = createExternalMessage(ExternalMessageTypes::RequestToClaimShard, *m_targetShard.get());
			msg.send();
		}
	}
}

void Worm::onAte()
{
	if (isHost()) {
		// broadcast message
		ObjectMessage msg = createInternalMessage(WM_Ate, NetworkMessageDestination::Clients);
		msg.send();
	}
}

void Worm::onAttack(ClientID clientID, float damage)
{
	m_attackTimer = m_attackTime;
	// play attack animation
	static_cast<HeadPiece*>(m_wormPieces[0].get())->mesh.setAnimation((size_t)HeadPiece::BugAnimation::Bite, 1);
	// play attack sound
	m_sound_bugAttack.setPosition(m_armaturePoints[0].getPosition());
	m_sound_bugAttack.play();

	// do damage
	if (clientID == Network::getInstance()->getClientId()) // if me
	{
		float3 knockback = getScene()->getPlayer().getPosition() - m_armaturePoints[0].getPosition();
		knockback.Normalize();
		getScene()->getPlayer().dealDamage(damage, CLIENT_ID_NULL, NetShared::DamageType::Bug, knockback * m_knockbackStrength);
	}

	if (isHost())
	{
		// send attack message
		ObjectMessage message = createInternalMessage(WM_Attacked, NetworkMessageDestination::Clients);
		message << damage;
		message << clientID;
		message.send();
	}
}

void Worm::onTerrainDestruction(float3 position, float radius)
{
	getScene()->m_mc->damageSphere(position, radius, 0.5f);
	// play dig sound
	m_sound_bugDig.setPosition(position);
	m_sound_bugDig.play();
	// sync destruction
	if (isHost())
	{
		ObjectMessage message = createInternalMessage(WormMessage::WM_TerrainDestruction, NetworkMessageDestination::Clients);
		message << position;
		message << radius;
		message.send();
	}
}

void Worm::onBodyPickHit(size_t bodyIndex)
{
	m_wormPieces[bodyIndex]->damageAnimation = 0; // start damage animation
	// play hit sound
	m_sound_bugTakeDamage.setPosition(m_armaturePoints[bodyIndex].getPosition());
	m_sound_bugTakeDamage.play();
}

void Worm::onBodySphereHit(const std::vector<int>& bodyHits)
{
	for (size_t i = 0; i < bodyHits.size(); i++)
		m_wormPieces[bodyHits[i]]->damageAnimation = 0;
}

bool Worm::mayAttack() const
{
	return m_attackTimer == 0;
}

void Worm::calcPath(float3 startPosition, float3 endPosition)
{
	if (m_pathRequestId != 0)
		getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
	m_pathRequestId = getScene()->m_pathfindingManager.pushPathRequest(startPosition, endPosition, m_pathfindingParameters);
}

void Worm::evaluateGoal()
{
	if (m_aggro)
	{
		bool validAggro = true;
		// get hunted player position
		float3 position;
		if (m_state == WormState::HuntingPlayer && m_targetPlayer) {
			position = m_targetPlayer->getPlayerObject()->getPosition();
			validAggro &= ((position - getPosition()).Length() < m_sensingRange); // check if within sensing range
			validAggro &= m_targetPlayer->isAlive(); // check if player is alive
		}
		else
			validAggro = false;
		if (validAggro)
			return; // aggro overrides normal behaviour
		else
			m_aggro = false;
	}

	if (m_state == WormState::EatingShard)
		return; // wait until finished eating shard (or if aggro)

	WormState desiredWormState = Idle;
	PlayerObject* targetPlayer = nullptr;
	std::shared_ptr<MineralShard> targetShard;
	float bestScore = 0;
	// players
	// TEMPORARY CODE!
	// Disable aggro for GDC playtest
	//const auto& playerStates = *getScene()->getGameObjects<PlayerState>();
	//for (auto playerState : playerStates) {
	//	if (playerState->isInitialized()) {
	//		PlayerObject* playerObj = playerState->getPlayerObject();
	//		bool isTargetable = !playerObj->hasTag(Taggable::Tag_ExcludeAsTargetForLarry);
	//		if (isTargetable) {
	//			float3 position = playerObj->getPosition();
	//			float distance = (position - getPosition()).Length();
	//			float3 groundPosition;
	//			bool validPosition = (m_state == WormState::HuntingPlayer ?
	//				true :
	//				onReachablePosition(position, groundPosition));
	//			if (validPosition)
	//			{
	//				int mineralCount = playerObj->getBagScore();
	//				float score = calcScore(position, mineralCount);
	//				if (score != -1 && score > bestScore)
	//				{
	//					bestScore = score;
	//					desiredWormState = WormState::HuntingPlayer;
	//					targetPlayer = playerObj;
	//				}
	//			}
	//		}
	//	}
	//}
	// shards
	if (m_mineralCount < m_mineralCapacity) // worm isnt full of minerals
	{
		const std::vector<std::shared_ptr<MineralShard>>& shards = *getScene()->getGameObjects<MineralShard>();
		for (size_t i = 0; i < shards.size(); i++)
		{
			if (!shards[i]->isTargetForBug() || shards[i].get() == m_targetShard.get())
			{
				float score = calcScore(shards[i]->getPosition(), 30);
				if (score != -1 && score > bestScore)
				{
					bestScore = score;
					desiredWormState = WormState::HuntingShard;
					targetShard = shards[i];
				}
			}
		}
	}

	bool changeState = false;
	if (desiredWormState == HuntingShard && m_state == HuntingShard && m_targetShard.get() != targetShard.get())
		changeState = true;
	else if (desiredWormState == HuntingPlayer && m_state == HuntingPlayer && m_targetPlayer != targetPlayer)
		changeState = true;
	else if (desiredWormState != m_state)
		changeState = true;
	if (changeState) {
		switch (desiredWormState)
		{
		case Worm::Idle:
			changeState_idle();
			break;
		case Worm::HuntingShard:
			changeState_shard(targetShard);
			break;
		case Worm::HuntingPlayer:
			changeState_player(targetPlayer);
			break;
			break;
		}
	}
}

bool Worm::traversePathfinding(float dt)
{
	if (m_activePointIndex == -1 || m_pathfinding_active.size() == 0) {
		m_velocity -= m_velocity * pow(m_deacceleration, dt);
	}
	else {
		float3 target = m_pathfinding_active[m_activePointIndex];
		// Move towards target
		accelerateTowardsTarget(target, m_pathfinding_active.back(), dt);
		// check distance to pathfinding point
		if ((target - getPosition()).Length() < m_checkpointDistance)
		{
			if (isHost())
			{
				// destroy terrain
				if (getScene()->m_mc->isInGround(target))
					onTerrainDestruction(getPosition(), getDestructionRadius());
			}
			// Handle path index
			if (m_activePointIndex == m_pathfinding_active.size() - 1) // reached end
			{
				m_pathfinding_active.clear();
				m_activePointIndex = -1;
				return true;
			}
			else
				m_activePointIndex++; // next point in pathfinding
		}
	}
	return false;
}

float4x4 Worm::interpolateRotationMatrices(float4x4 mat1, float4x4 mat2, float factor)
{
	float3 mat1Right = float3::Transform(float3(1, 0, 0), mat1);
	float3 mat1Up = float3::Transform(float3(0, 1, 0), mat1);
	float3 mat1Forward = float3::Transform(float3(0, 0, 1), mat1);
	float3 mat2Right = float3::Transform(float3(1, 0, 0), mat2);
	float3 mat2Up = float3::Transform(float3(0, 1, 0), mat2);
	float3 mat2Forward = float3::Transform(float3(0, 0, 1), mat2);
	float3 interpolatedRight = Lerp(mat1Right, mat2Right, factor);
	interpolatedRight.Normalize();
	float3 interpolatedUp = Lerp(mat1Up, mat2Up, factor);
	interpolatedUp.Normalize();
	float3 interpolatedForward = Lerp(mat1Forward, mat2Forward, factor);
	interpolatedForward.Normalize();
	return float4x4(interpolatedRight, interpolatedUp, interpolatedForward);
}

Transformation Worm::interpolateTransformations(Transformation transform1, Transformation transform2, float interpolation)
{
	Transformation ret;
	ret.setPosition(Lerp<float3>(transform1.getPosition(), transform2.getPosition(), interpolation));
	ret.setScale(Lerp<float3>(transform1.getScale(), transform2.getScale(), interpolation));
	ret.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(interpolateRotationMatrices(transform1.getRotationMatrix(), transform2.getRotationMatrix(), interpolation)));
	return ret;
}

float4x4 Worm::createRotationMatrix(float3 forward, float3 approxUp)
{
	forward.Normalize();
	approxUp.Normalize();
	float3 right = approxUp.Cross(forward);
	right.Normalize();
	float3 up = forward.Cross(right);
	up.Normalize();
	return float4x4(right, up, forward);
}

void Worm::setupWormParts(size_t pieceCount)
{
	m_wormPieceCount = pieceCount;
	m_wormPieces.resize(m_wormPieceCount);
	m_armaturePoints.resize(m_wormPieceCount + 1);
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		if (i == 0)
			m_wormPieces[i] = std::make_shared<HeadPiece>(); // first
		else if (i == m_wormPieceCount - 1)
			m_wormPieces[i] = std::make_shared<TailPiece>(); // last
		else
			m_wormPieces[i] = std::make_shared<BodyPiece>(); // middle
		m_wormPieces[i]->parentObject = this;
		m_wormPieces[i]->link(getScene());
		m_wormPieces[i]->setup();
		m_wormPieces[i]->setScale(m_wormScale);
	}
}

void Worm::updateWormParts(float dt)
{
	if (m_transformHistory.size() == 0)
		return;

	// simulate worm points
	float partSize = 1.02f * m_wormScale;
	float interpolation = (1 - pow(m_headSmoothFactor, dt));
	for (size_t i = 0; i < m_wormPieceCount + 1; i++)
	{
		float bodyDistance = i * partSize - m_transformHistory_distance;
		if (bodyDistance >= 0)
		{
			float historyIndexF = bodyDistance / m_transformHistory_distanceStep;
			int historyIndex = (int)floor(historyIndexF);
			float historyFrac = historyIndexF - historyIndex;

			if (historyIndex < 0 || historyIndex + 1 >= (int)m_transformHistory.size())
				continue; // is outside transform history

			Transformation t = interpolateTransformations(m_transformHistory[historyIndex], m_transformHistory[(size_t)historyIndex + 1], historyFrac);
			m_armaturePoints[i] = t;
		}
		else
		{
			float interpolation = -bodyDistance / m_transformHistory_distance;
			Transformation t = interpolateTransformations(m_transformHistory[0], *this, interpolation);
			m_armaturePoints[i] = t;
		}
	}

	// place mesh parts on armature
	for (size_t i = 0; i < m_wormPieceCount; i++)
		m_wormPieces[i]->update(m_armaturePoints, i, dt);
}

float Worm::getGrowFactor() const
{
	return (float)m_mineralCount / m_mineralCapacity;
}

float Worm::getDesiredScale() const
{
	return Lerp(m_wormScaleRange.x, m_wormScaleRange.y, getGrowFactor());
}

float Worm::getDestructionRadius() const
{
	return Lerp(m_destructionRadiusRange.x, m_destructionRadiusRange.y, getGrowFactor());
}

void Worm::reevaluateScale(float newScale)
{
	m_wormScale = newScale;
	for (size_t i = 0; i < m_wormPieceCount; i++)
		m_wormPieces[i]->setScale(m_wormScale);
}

void Worm::accelerateTowardsTarget(float3 target, float3 destination, float dt)
{
	float velSpeed = m_velocity.Length();
	float3 velDir = m_velocity;
	velDir.Normalize();
	float3 desiredVelocity = target - getPosition();
	desiredVelocity.Normalize();
	desiredVelocity *= m_desiredVelocity; // desired speed
	desiredVelocity *= Clamp<float>((getPosition() - destination).Length(), 0, 0.4f) / 0.4f; // slowdown speed at destination
	float acceleration = (m_velocity.Length() < desiredVelocity.Length() ? m_acceleration : m_deacceleration); // deaccelerate faster than accelerate
	m_velocity += (desiredVelocity - m_velocity) * pow(acceleration, dt);
}

void Worm::updateDataFlowRotation()
{
	float3 tempUp = getScene()->m_mc->getDataFieldFlow(getPosition(), 2);
	float3 up = (tempUp.Length() == 0 ? float3::TransformNormal(float3::Up, getRotationMatrix()) : tempUp);
	up.Normalize();
	setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(createRotationMatrix(m_velocity, up)));
}

bool Worm::onReachablePosition(float3 position, float3& groundPosition) const
{
	float distance = 10;
	float3 iPos, iNormal;
	if (getScene()->m_mc->raycast(position, float3(0, -1, 0), distance, iPos, iNormal) && distance < 0.6f) {
		groundPosition = iPos;
		return true;
	}
	return false;
}

void Worm::setSpeed(WormState state)
{
	switch (state)
	{
	case Worm::Idle:
		m_desiredVelocity = m_desiredVelocity_idle;
		break;
	case Worm::HuntingShard:
		m_desiredVelocity = m_desiredVelocity_huntShard;
		break;
	case Worm::HuntingPlayer:
		m_desiredVelocity = m_desiredVelocity_huntPlayer;
		break;
	}
}

void Worm::clearPath()
{
	m_pathfinding_active.clear();
	m_activePointIndex = -1;
	getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
	m_pathRequestId = 0;
}

void Worm::changeState(WormState state)
{
	if (m_targetShard.get())
		m_targetShard->markAsBugTarget(false);
	m_targetShard.reset();
	m_targetPlayer = nullptr;

	setSpeed(state);

	clearPath();
	m_state = state;

	m_outOfReachTimer = 0;
	m_attackTimer = 0;
	m_eatingTimer = 0;

	if (isHost())
	{
		ObjectMessage message = createInternalMessage(WM_StateChange, NetworkMessageDestination::Clients);
		message << m_state;
		message.send();
	}
}

void Worm::changeState_idle()
{
	changeState(WormState::Idle);
}

void Worm::changeState_shard(std::shared_ptr<MineralShard> shard)
{
	changeState(WormState::HuntingShard);
	m_targetShard = shard;
	m_targetShard->markAsBugTarget(true);
}

void Worm::changeState_player(PlayerObject* player)
{
	changeState(WormState::HuntingPlayer);
	m_targetPlayer = player;

	if (isHost())
	{
		m_targetClientId = m_targetPlayer->getClientId();
		ObjectMessage message = createInternalMessage(WM_HuntingPlayer, NetworkMessageDestination::Clients);
		message << m_targetClientId;
		message.send();
	}
}

float Worm::calcScore(float3 position, int mineralValue)
{
	float score = -1;
	float distance = (position - getPosition()).Length();
	if (distance < m_sensingRange) {
		if (mineralValue >= MINERAL_AGGRO_COUNT)
			score = mineralValue * (1 - distance / m_sensingRange);
	}
	return score;
}

void Worm::onInternalMessage(int type, DataStream& message)
{
	WormMessage state = (WormMessage)type;
	switch (state)
	{
	case WormMessage::WM_StateChange: {
		int state;
		message >> state;
		WormState wormState = (WormState)state;
		changeState(wormState);
		break;
	}
	case WormMessage::WM_Path: {
		std::vector<float3> pathPoints;
		float3 position;
		message >> pathPoints >> position;
		// set path
		m_pathfinding_active = pathPoints;
		m_activePointIndex = 0;
		// set position
		setPosition(position);
		break;
	}
	case WormMessage::WM_Death: {
		m_playDeathAnimation = true;
		break;
	}
	case WormMessage::WM_Eat: {
		onEat();
		break;
	}
	case WormMessage::WM_Ate: {
		onAte();
		break;
	}
	case WormMessage::WM_Grow: {
		int shardAmount;
		message >> shardAmount;
		m_mineralCount += shardAmount;
		break;
	}
	case WormMessage::WM_TerrainDestruction: {
		float3 position;
		float radius;
		message >> position >> radius;
		onTerrainDestruction(position, radius);
		break;
	}
	case WormMessage::WM_ToHost_DamageRay: {
		if (isHost()) {
			float damage;
			int bodyIndex;
			ClientID serverID;
			message >> damage >> bodyIndex >> serverID;
			onBodyPickHit(bodyIndex);
			doDamage(damage);
			aggroOnPlayer(serverID);
		}
		break;
	}
	case WormMessage::WM_DamageRay: {
		float damage;
		int bodyIndex;
		ClientID serverID;
		message >> damage >> bodyIndex >> serverID;
		onBodyPickHit(bodyIndex);
		break;
	}
	case WormMessage::WM_ToHost_DamageSphere: {
		if (isHost()) {
			float damage;
			std::vector<int> bodyHits;
			ClientID serverID;
			message >> damage >> bodyHits >> serverID;
			for (size_t i = 0; i < bodyHits.size(); i++)
				m_wormPieces[bodyHits[i]]->damageAnimation = 0;
			doDamage(damage);
			aggroOnPlayer(serverID);
		}
		break;
	}
	case WormMessage::WM_DamageSphere: {
		float damage;
		std::vector<int> bodyHits;
		int serverID;
		message >> damage >> bodyHits >> serverID;
		onBodySphereHit(bodyHits);
		break;
	}
	case WormMessage::WM_Attacked: {
		float damage;
		ClientID serverId;
		message >> damage >> serverId;
		onAttack(serverId, damage);
		break;
	}
	case WormMessage::WM_HuntingPlayer: {
		ClientID clientId;
		message >> clientId;
		m_targetClientId = clientId;
	}
	}
}

void Worm::onExternalMessage(int type, NetworkID networkId_sender, DataStream& message)
{
	if (getScene() == nullptr)
		return;
	if (!isHost())
		return; // expects to be host

	ExternalMessageTypes msgType = (ExternalMessageTypes)type;
	switch (msgType)
	{
	case RequestToClaimShardResponse: {
		bool claimResponse;
		message >> claimResponse;
		int shardAmount;
		message >> shardAmount;
		if (claimResponse) {
			m_mineralCount += shardAmount; // grow if request accepted

			// broadcast grow message
			ObjectMessage msg = createInternalMessage(WormMessage::WM_Grow, NetworkMessageDestination::Clients);
			msg << shardAmount;
			msg.send();
		}
		break;
	}
	}
}

DirectX::BoundingBox Worm::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

bool Worm::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal) const
{
	if (m_playDeathAnimation)
		return false;

	bool hit = false;
	for (size_t i = 0; i < m_wormPieceCount; i++)
		hit |= m_wormPieces[i]->raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
	return hit;
}

void Worm::_update(float dt)
{
	if (!m_playDeathAnimation)
	{
		Profiler::start("Bug");
		Transformation previousTransform = *this;

		collectMessages();
		if (!isHost()) {
			// is client, emulate
			// ...
		}
		else {
			// is host, simulate

			// Debugging purpose
			/*if (IO::keyPressed(DirectX::Keyboard::F))
			{
				float3 rayPos = Graphics::getInstance()->getActiveCamera().getPosition();
				float3 rayDir = Graphics::getInstance()->getActiveCamera().getForward();
				float3 intersectionPos, intersectionNormal;
				float distance = 100;
				if (getScene()->m_mc->raycast(rayPos, rayDir, distance, intersectionPos, intersectionNormal)) {
					goToPoint(intersectionPos);
					getScene()->m_mc->beginPathfinding(getPosition(), intersectionPos);
				}
			}*/

			std::vector<float3> pathPoints;
			if (getScene()->m_pathfindingManager.popPathRequest(m_pathRequestId, pathPoints)) {
				m_pathRequestId = 0;
				if (pathPoints.size() > 0)
				{
					// append path
					m_pathfinding_active.insert(m_pathfinding_active.end(), pathPoints.begin(), pathPoints.end());
					if (m_activePointIndex != -1)
						m_pathfinding_active.erase(m_pathfinding_active.begin(), m_pathfinding_active.begin() + m_activePointIndex); // erase traversed path
					m_activePointIndex = 0;
					// send message
					ObjectMessage message = createInternalMessage(WM_Path, NetworkMessageDestination::Clients);
					message << m_pathfinding_active;
					message << getPosition();
					message.send();
				}
			}

			Profiler::start("evaluateGoal");
			evaluateGoal();
			Profiler::stop();

			Profiler::start("state");
			switch (m_state)
			{
			case Worm::Idle: {
				if (m_activePointIndex == -1 && m_pathRequestId == 0) // no path
				{
					// Go to random position
					float3 rDir = RandomFloat3(-1, 1);
					rDir.Normalize();
					rDir *= RandomFloat(2, 5);
					float3 rPosition = getPosition() + rDir;
					if (getScene()->m_mc->isOnEdge(rPosition))
						calcPath(getPosition(), rPosition);
				}
				else {
					int remainingPathNodes = (int)m_pathfinding_active.size() - m_activePointIndex;
					if (remainingPathNodes < 7 && m_pathRequestId == 0) {
						// Go to random position
						float3 rDir = RandomFloat3(-1, 1);
						rDir.Normalize();
						rDir *= RandomFloat(2, 5);
						float3 rPosition = getPosition() + rDir;
						if (getScene()->m_mc->isOnEdge(rPosition))
							calcPath(m_pathfinding_active.back(), rPosition);
					}
				}
				break;
			}
			case Worm::HuntingShard: {
				float3 target = m_targetShard->getPosition();
				if (m_activePointIndex == -1 && m_pathRequestId == 0) // No path
				{
					bool withinRange = ((target - getPosition()).Length() < m_eatingRange);
					if (withinRange) {
						onEat(); // need to call onEat here as need targetShard data.
						// change state to eating and wait until finished
						changeState(WormState::EatingShard);
					}
					else {
						// find
						calcPath(getPosition(), target);
					}
				}
				break;
			}
			case Worm::EatingShard: {
				m_eatingTimer += dt;
				if (m_eatingTimer >= m_eatTime) {
					static_cast<HeadPiece*>(m_wormPieces[0].get())->mesh.setAnimation((size_t)HeadPiece::BugAnimation::Idle, 1);
					m_eatingTimer = 0;
					onAte();
					changeState_idle(); // finished eating
				}
				break;
			}
			case Worm::HuntingPlayer: {
				float3 target = (m_state == HuntingPlayer ? m_targetPlayer->getPlayerObject()->getPosition() : getScene()->getPlayer().getPosition());
				float distance = (target - getPosition()).Length();
				bool withinAttackRange = (distance < m_attackingRange);
				if (withinAttackRange)
				{
					if (mayAttack())
					{
						// attack
						onAttack(m_targetPlayer->getClientId(), m_attackDamage);
					}
				}

				float3 groundPosition;
				//bool validPosition = (getScene()->m_mc->isInGround(target) || getScene()->m_mc->isOnEdge(target));
				bool validPosition = onReachablePosition(target, groundPosition);
				if (m_activePointIndex == -1 && m_pathRequestId == 0) // no path
				{
					if (validPosition && (getPosition() - target).Length() > m_attackingRange) // out of range
						calcPath(getPosition(), groundPosition);
				}
				else if (m_activePointIndex != -1 && m_pathRequestId == 0) // have path
				{
					if (validPosition && (m_pathfinding_active.back() - target).Length() > m_attackingRange) // destination is out of reach
						calcPath(m_pathfinding_active.back(), groundPosition);
				}

				if (!validPosition) {
					m_outOfReachTimer += dt;
					if (m_outOfReachTimer > m_submissionTime)
						changeState_idle();
				}
				else
					m_outOfReachTimer = 0;

				break;
			}
			}
			Profiler::stop();
		}

		// Update walking sound
		{
			float alpha = 0.01f;
			float3 armaturePos = m_armaturePoints[0].getPosition();

			if (m_velocity.Length() >= m_desiredVelocity_huntPlayer - alpha)
			{
				m_sound_bugWalking.stop();
				if (!m_sound_bugWalkingAngry.isPlaying())
				{
					m_sound_bugWalkingAngry.play();
				}
				m_sound_bugWalkingAngry.setPosition(armaturePos);
			}
			else if (m_velocity.Length() >= alpha)
			{
				m_sound_bugWalkingAngry.stop();
				if (!m_sound_bugWalking.isPlaying())
				{
					m_sound_bugWalking.play();
				}
				m_sound_bugWalking.setPosition(armaturePos);
			}
			else
			{
				m_sound_bugWalking.stop();
				m_sound_bugWalkingAngry.stop();
			}
		}

		// Update hissing sound
		if (m_state == WormState::HuntingPlayer)
		{
			m_sound_bugHiss.setPosition(m_armaturePoints[0].getPosition());
			if (!m_sound_bugHiss.isPlaying())
			{
				m_sound_bugHiss.play();
			}
		}
		else
		{
			if (m_sound_bugHiss.isPlaying())
			{
				m_sound_bugHissEnd.setPosition(m_armaturePoints[0].getPosition());
				m_sound_bugHiss.stop();
				m_sound_bugHissEnd.play();
			}
		}

		// Request larry music
		if (m_state == WormState::HuntingPlayer && m_targetClientId != CLIENT_ID_NULL) {
			// if local player
			if (Network::getInstance()->getClientId() == m_targetClientId) {
				getScene()->m_musicManager.requestTrack_withTimer(TrackType::Larry, 1.5f); // request larry music
			}
		}

		// Update scale animation
		m_wormScale += (getDesiredScale() - m_wormScale) * (1 - pow(m_headSmoothFactor, dt));
		reevaluateScale(m_wormScale);

		// update attack timer
		bool attackNotFinished = (m_attackTimer != 0);
		m_attackTimer = max(m_attackTimer - dt, 0);
		if (attackNotFinished && m_attackTimer == 0) {
			static_cast<HeadPiece*>(m_wormPieces[0].get())->mesh.setAnimation((size_t)HeadPiece::BugAnimation::Idle, 1); // return to idle animation
		}

		// position
		Profiler::start("traverse pathfinding");
		traversePathfinding(dt);
		Profiler::stop();
		move(m_velocity * dt);
		// rotation
		updateDataFlowRotation();

		// Update transform history
		Profiler::start("transform history");
		Transformation nextTransform = *this;
		m_transformHistory_distance += (nextTransform.getPosition() - previousTransform.getPosition()).Length();
		if (m_transformHistory_distance > m_transformHistory_distanceStep)
		{
			m_transformHistory_distance -= m_transformHistory_distanceStep;
			m_transformHistory.insert(m_transformHistory.begin(), nextTransform);

			float partSize = 1.5f * m_wormScale * 0.85f;
			float totalLength = partSize * m_wormPieceCount;
			int maxHistoryPoints = (int)ceil(totalLength / m_transformHistory_distanceStep) + 1;
			if (m_transformHistory.size() > maxHistoryPoints)
				m_transformHistory.erase(m_transformHistory.end() - 1);
		}
		Profiler::stop();

		// update worm parts
		updateWormParts(dt);

		// imgui properties
		//if (ImGui::Begin("Worm Settings")) {
		//	ImGui::SliderFloat("Acceleration", &m_acceleration, 0, 1);
		//	ImGui::SliderFloat("Desired Velocity", &m_desiredVelocity, 0, 10);
		//}
		//ImGui::End();
		Profiler::stop();
	}
	else
	{
		if (!m_sound_bugInflate.isPlaying())
		{
			m_sound_bugInflate.setPosition(m_armaturePoints[0].getPosition());
			m_sound_bugInflate.play();
		}

		if (m_sound_bugHiss.isPlaying())
		{
			m_sound_bugHissEnd.setPosition(m_armaturePoints[0].getPosition());
			m_sound_bugHiss.stop();
			m_sound_bugHissEnd.play();
		}

		// Death Animation
		m_deathAnimationTimer += dt;
		if (m_deathAnimationTimer >= m_deathAnimationDuration)
		{
			onDeath();
		}
		else
		{
			float deathFactor = m_deathAnimationTimer / m_deathAnimationDuration;
			float deathScale = sin(deathFactor * DirectX::XM_PI / 2);
			deathScale = Map(deathScale, 0.f, 1.f, 1.f, 1.3f);
			for (size_t i = 0; i < m_wormPieces.size(); i++)
				m_wormPieces[i]->setScale(m_wormScale * deathScale);
		}
	}
}

bool Worm::damageRay(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float damage, ClientID clientId)
{
	if (m_playDeathAnimation)
		return false;

	int bodyIndex = -1;
	for (size_t i = 0; i < m_wormPieceCount; i++)
		if (m_wormPieces[i]->raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
			bodyIndex = (int)i;
	if (bodyIndex != -1) {
		if (damage > 0) {
			onBodyPickHit(bodyIndex);

			if (isHost())
			{
				doDamage(damage);
				aggroOnPlayer(clientId);
				ObjectMessage message = createInternalMessage(WM_DamageRay, NetworkMessageDestination::Clients);
				message << damage;
				message << bodyIndex;
				message << clientId;
				message.send();
			}
			else
			{
				ObjectMessage message = createInternalMessage(WM_ToHost_DamageRay, NetworkMessageDestination::Host);
				message << damage;
				message << bodyIndex;
				message << clientId;
				message.send();
			}
		}

		return true;
	}
	return false;
}

bool Worm::damageSphere(float3 spherePosition, float sphereRadius, float damage, ClientID clientId)
{
	if (m_playDeathAnimation)
		return false;

	damage /= m_wormPieceCount; // scale damage

	std::vector<int> bodyHits;
	bool anyHit = false;
	float damageSum = 0;
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		Transformation t = m_wormPieces[i]->getTransform();
		float distance = (spherePosition - t.getPosition()).Length();
		float bodyRadius = t.getScale().x;
		if (distance < sphereRadius + bodyRadius)
		{
			bodyHits.push_back((int)i);
			damageSum += damage;
			anyHit = true;
		}
	}
	if (anyHit)
	{
		onBodySphereHit(bodyHits);

		if (isHost())
		{
			// send damage message
			ObjectMessage message = createInternalMessage(WM_DamageSphere, NetworkMessageDestination::Clients);
			message << damageSum;
			message << bodyHits;
			message << clientId;
			message.send();
			// do damage and send death message if died
			doDamage(damageSum);
			aggroOnPlayer(clientId);
		}
		else {
			ObjectMessage message = createInternalMessage(WM_ToHost_DamageSphere, NetworkMessageDestination::Host);
			message << damageSum;
			message << bodyHits;
			message << clientId;
			message.send();
		}
		return true;
	}
	return false;
}

bool Worm::damageCylinder(float3 cylinderStartPos, float3 cylinderEndPos, float cylinderRadius, float damage, ClientID clientId)
{
	if (m_playDeathAnimation)
		return false;

	damage /= m_wormPieceCount; // scale damage

	float3 cylinderDir = cylinderEndPos - cylinderStartPos;
	cylinderDir.Normalize();

	std::vector<int> bodyHits;
	bool anyHit = false;
	float damageSum = 0;
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		Transformation t = m_wormPieces[i]->getTransform();
		float3 wormPiecePos = t.getPosition();
		float bodyRadius = t.getScale().x;

		if (SphereCylinderIntersection(cylinderStartPos, cylinderEndPos, cylinderRadius, wormPiecePos, bodyRadius))
		{
			bodyHits.push_back((int)i);
			damageSum += damage;
			anyHit = true;
		}
	}

	if (anyHit)	///////////////////////////////////// Fix this /////////////////////////////////////
	{
		onBodySphereHit(bodyHits);

		if (isHost())
		{
			// send damage message
			ObjectMessage message = createInternalMessage(WM_DamageSphere, NetworkMessageDestination::Clients);
			message << damageSum;
			message << bodyHits;
			message << clientId;
			message.send();
			// do damage and send death message if died
			doDamage(damageSum);
			aggroOnPlayer(clientId);
		}
		else {
			ObjectMessage message = createInternalMessage(WM_ToHost_DamageSphere, NetworkMessageDestination::Clients);
			message << damageSum;
			message << bodyHits;
			message << clientId;
			message.send();
		}
	}

	return anyHit;
}

void Worm::doDamage(float damage)
{
	if (m_playDeathAnimation)
		return;

	m_health = Clamp<float>(m_health - damage, 0, m_maxHealth);
	if (m_health == 0)
	{
		m_playDeathAnimation = true;
		// send death message
		createInternalMessage(WM_Death, NetworkMessageDestination::Clients).send();
	}
}

void Worm::onDestruction()
{
	getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
}

void Worm::aggroOnPlayer(ClientID clientId)
{
	if (m_aggro && m_targetClientId == clientId)
		return; // already hunting target

	// check enemies
	const auto& playerStates = *getScene()->getGameObjects<PlayerState>();
	for (auto playerState : playerStates) {
		if (playerState->isInitialized()) {
			PlayerObject* player = playerState->getPlayerObject();
			bool isTargetable = !player->hasTag(Taggable::Tag_ExcludeAsTargetForLarry);
			if (isTargetable && player->getClientId() == clientId)
			{
				changeState_player(player);
				m_aggro = true;
				break;
			}
		}
	}
}

Worm::Worm() : GameObject(Identifier::GetClassID<Worm>(), PhysicsType::None, false)
{

}

Worm::~Worm()
{
	m_sound_bugHiss.stop();
	m_sound_bugWalking.stop();
	m_sound_bugWalkingAngry.stop();
}

void Worm::HeadPiece::update(const std::vector<Transformation>& skeleton, size_t i, float dt)
{
	mesh.update(dt);

	// body position
	size_t armatureIdx = i + 1;
	float3 midPoint = (skeleton[armatureIdx - 1].getPosition() + skeleton[armatureIdx].getPosition()) / 2;
	mesh.setPosition(midPoint);
	// body rotation
	float3 forward = skeleton[armatureIdx - 1].getPosition() - skeleton[armatureIdx].getPosition();
	forward.Normalize();
	float3 up = float3::TransformNormal(float3::Up, skeleton[armatureIdx].getRotationMatrix());
	mesh.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(createRotationMatrix(forward, up)));
	// Damage wiggle animation
	if (forward.Length() > 0)
	{
		// Worm Wiggle Animation Graph https://www.desmos.com/calculator/iyrowkbgx0
		float pi = DirectX::XM_PI;
		float x = damageAnimation;
		float waveIntensity = pow(1.f - x, 3.f);
		float angleOffset = sin(x * pi * 0.5f * damageWiggleWaves) * waveIntensity * damageWiggleAngleIntensity;
		mesh.rotateByAxis(forward, angleOffset);
	}

	damageAnimation = min(damageAnimation + dt / damageAnimationLength, 1);
	float animationFactor = (float)pow(damageAnimation - 1, 2);
	mesh.setColor(Lerp(bodyColor, damagedBodyColor, animationFactor));
}

void Worm::HeadPiece::draw()
{
	Scene* scene = SceneItem::getScene();
	if (scene != nullptr) {
		UINT renderingSpace = DrawableAnimation::RenderingSpace::WorldSpace;
		mesh.setRenderingSpace(renderingSpace);
	}

	mesh.draw();

	// Collision Sphere (DEBUG)
	//DirectX::BoundingSphere sphere = getBoundingSphere();
	//Graphics::getInstance()->debugDraw_model("sphere.fbx", sphere.Center, DirectX::SimpleMath::Quaternion(), float3(sphere.Radius), float3(1.f));
}

void Worm::HeadPiece::setScale(float _scale)
{
	scale = _scale;
	mesh.setScale(scale);
}

void Worm::HeadPiece::setup()
{
	mesh.load("bugHead.fbx"); // centipede_head.fbx
	mesh.setAnimation((size_t)BugAnimation::Idle, 1);
}

bool Worm::HeadPiece::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return SphereRayIntersection(rayPosition, rayDirection, distance, getBoundingSphere(), intersectionPosition, intersectionNormal);
}

Transformation Worm::HeadPiece::getTransform()
{
	return mesh;
}

DirectX::BoundingSphere Worm::HeadPiece::getBoundingSphere() const
{
	return DirectX::BoundingSphere(mesh.getPosition(), collisionRadius);
}

void Worm::BodyPiece::update(const std::vector<Transformation>& skeleton, size_t i, float dt)
{
	// body position
	size_t armatureIdx = i + 1;
	float3 midPoint = (skeleton[armatureIdx - 1].getPosition() + skeleton[armatureIdx].getPosition()) / 2;
	mesh.setPosition(midPoint);
	// body rotation
	float3 forward = skeleton[armatureIdx - 1].getPosition() - skeleton[armatureIdx].getPosition();
	forward.Normalize();
	float3 up = float3::TransformNormal(float3::Up, skeleton[armatureIdx].getRotationMatrix());
	mesh.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(createRotationMatrix(forward, up)));
	// Damage wiggle animation
	if (forward.Length() > 0)
	{
		// Worm Wiggle Animation Graph https://www.desmos.com/calculator/iyrowkbgx0
		float pi = DirectX::XM_PI;
		float x = damageAnimation;
		float waveIntensity = pow(1.f - x, 3.f);
		float angleOffset = sin(x * pi * 0.5f * damageWiggleWaves) * waveIntensity * damageWiggleAngleIntensity;
		mesh.rotateByAxis(forward, angleOffset);
	}

	for (size_t iLeg = 0; iLeg < 2; iLeg++)
	{
		WormLeg& leg = legs[iLeg];

		float backLegLength = 1.05f * scale;
		float clawLength = 1.0f * scale;
		float legLengthMax = backLegLength + clawLength;
		float legLengthMin = abs(backLegLength - clawLength);
		float3 legPos = float3::Transform(leg.legOffset, mesh.getMatrix());
		float3 legRay = float3::TransformNormal(float3::Up, mesh.getMatrix());
		legRay.Normalize();
		float3 rayOut = float3::TransformNormal(leg.desiredDirection, mesh.getMatrix());
		rayOut.Normalize();
		float r = ((legLengthMax + legLengthMin) / 2) / legLengthMax;
		float3 rayStart = legPos + (rayOut * r - legRay * sin(cosh(r))) * legLengthMax;
		float distanceToTarget = (leg.desiredTarget - legPos).Length();
		if (distanceToTarget < legLengthMin || distanceToTarget > legLengthMax) // is out of reach
		{
			// find new leg target
			float rayDist = sin(cosh(r)) * legLengthMax * 2;
			float3 intersectionPosition, intersectionNormal;
			if (getScene()->m_mc->shortRaycast(rayStart, legRay, rayDist, intersectionPosition, intersectionNormal))
				leg.desiredTarget = intersectionPosition; // found target
			else
				leg.desiredTarget = legPos + rayOut * (legLengthMax + legLengthMin) / 2; // no target (default placement)
		}

		// render raycast start/end points (DEBUGGING)
		//Graphics::getInstance()->debugDraw_model("sphere.fbx", rayStart, DirectX::SimpleMath::Quaternion(), float3(0.02f), float3(1.f));
		//Graphics::getInstance()->debugDraw_model("sphere.fbx", rayStart + legRay * sin(cosh(r)) * legLengthMax * 2, DirectX::SimpleMath::Quaternion(), float3(0.02f), float3(1.f));

		// animate leg movement
		leg.currentTarget += (leg.desiredTarget - leg.currentTarget) * (1 - (float)pow(0.000000001, dt));

		// place leg on armature
		// https://gamedev.stackexchange.com/questions/75756/sphere-sphere-intersection-and-circle-sphere-intersection
		{
			float3 source = legPos;
			float3 target = leg.currentTarget;

			// Calc knee point
			float r_1 = backLegLength, r_2 = clawLength;
			float3 toTarget = target - source;
			float d = toTarget.Length();
			float3 kneePoint;
			if (d > legLengthMin && d < legLengthMax)
			{
				float h = 0.5f + (r_1 * r_1 - r_2 * r_2) / (2 * d * d);
				float tr_i = r_1 * r_1 - h * h * d * d;
				float r_i = sqrt(tr_i);
				float3 circlePoint = source + toTarget * h;
				float3 planeNormal = toTarget;
				planeNormal.Normalize();

				float3 bodyUpVec = float3::TransformNormal(float3::Up, mesh.getMatrix());
				bodyUpVec.Normalize();
				float3 planeVector = planeNormal.Cross(bodyUpVec);
				planeVector.Normalize();
				float3 planeUp = planeVector.Cross(planeNormal);
				planeUp.Normalize();

				kneePoint = circlePoint + planeUp * r_i;
			}
			else
				kneePoint = source + r_1 * toTarget / d; // strech leg 
			// Set leg, claw position and rotation
			float3 bodyUp = float3::Transform(float3(0, 1, 0), mesh.getRotationMatrix());
			float3 legForward = kneePoint - source;
			legForward.Normalize();
			float3 legRight = bodyUp.Cross(legForward);
			legRight.Normalize();
			float3 legUp = legForward.Cross(legRight);
			legUp.Normalize();
			leg.leg.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(float4x4(legRight, legUp, legForward)));
			leg.leg.setPosition(source);
			float3 clawForward = target - kneePoint;
			clawForward.Normalize();
			float3 clawRight = legRight;
			clawRight.Normalize();
			float3 clawUp = clawForward.Cross(clawRight);
			clawUp.Normalize();
			leg.claw.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(float4x4(clawRight, clawUp, clawForward)));
			leg.claw.setPosition(kneePoint);

			// Render leg armature animation nodes (DEBUGGING)
			//Graphics::getInstance()->debugDraw_model("sphere.fbx", source, DirectX::SimpleMath::Quaternion(), float3(0.02f), float3(1.f));
			//Graphics::getInstance()->debugDraw_model("sphere.fbx", target, DirectX::SimpleMath::Quaternion(), float3(0.02f), float3(1.f));
			//Graphics::getInstance()->debugDraw_model("sphere.fbx", kneePoint, DirectX::SimpleMath::Quaternion(), float3(0.02f), float3(1.f));
		}
	}

	damageAnimation = min(damageAnimation + dt / damageAnimationLength, 1);
	float animationFactor = (float)pow(damageAnimation - 1, 2);
	mesh.setColor(Lerp(bodyColor, damagedBodyColor, animationFactor));
}

void Worm::BodyPiece::draw()
{
	Scene* scene = SceneItem::getScene();
	if (scene != nullptr) {
		UINT renderingSpace = DrawableAnimation::RenderingSpace::WorldSpace;
		mesh.setRenderingSpace(renderingSpace);
		legs[0].leg.setRenderingSpace(renderingSpace);
		legs[0].claw.setRenderingSpace(renderingSpace);
		legs[1].leg.setRenderingSpace(renderingSpace);
		legs[1].claw.setRenderingSpace(renderingSpace);
	}

	mesh.draw();
	legs[0].leg.draw();
	legs[0].claw.draw();
	legs[1].leg.draw();
	legs[1].claw.draw();
}

void Worm::BodyPiece::setScale(float _scale)
{
	scale = _scale;
	mesh.setScale(scale);
	legs[0].claw.setScale(scale);
	legs[0].leg.setScale(scale);
	legs[1].claw.setScale(scale);
	legs[1].leg.setScale(scale);
}

void Worm::BodyPiece::setup()
{
	mesh.load("bugBody.fbx");

	for (size_t iLeg = 0; iLeg < 2; iLeg++)
	{
		legs[iLeg].leg.load("bugLeg.fbx");
		legs[iLeg].claw.load("bugClaw.fbx");
	}
	legs[0].legOffset = float3(0.68f, -0.2f, 0);
	legs[0].desiredDirection = float3(1, 0, 1);
	legs[0].desiredDirection.Normalize();
	legs[1].legOffset = float3(-0.68f, -0.2f, 0);
	legs[1].desiredDirection = float3(-1, 0, 1);
	legs[1].desiredDirection.Normalize();
}

bool Worm::BodyPiece::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

Transformation Worm::BodyPiece::getTransform()
{
	return mesh;
}

void Worm::TailPiece::update(const std::vector<Transformation>& skeleton, size_t i, float dt)
{
	// body position
	size_t armatureIdx = i + 1;
	float3 midPoint = (skeleton[armatureIdx - 1].getPosition() + skeleton[armatureIdx].getPosition()) / 2;
	mesh.setPosition(midPoint);
	// body rotation
	float3 forward = skeleton[armatureIdx - 1].getPosition() - skeleton[armatureIdx].getPosition();
	forward.Normalize();
	float3 up = float3::TransformNormal(float3::Up, skeleton[armatureIdx].getRotationMatrix());
	mesh.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(createRotationMatrix(forward, up)));
	// Damage wiggle animation
	if (forward.Length() > 0)
	{
		// Worm Wiggle Animation Graph https://www.desmos.com/calculator/iyrowkbgx0
		float pi = DirectX::XM_PI;
		float x = damageAnimation;
		float waveIntensity = pow(1.f - x, 3.f);
		float angleOffset = sin(x * pi * 0.5f * damageWiggleWaves) * waveIntensity * damageWiggleAngleIntensity;
		mesh.rotateByAxis(forward, angleOffset);
	}

	damageAnimation = min(damageAnimation + dt / damageAnimationLength, 1);
	float animationFactor = (float)pow(damageAnimation - 1, 2);
	mesh.setColor(Lerp(bodyColor, damagedBodyColor, animationFactor));
}

void Worm::TailPiece::draw()
{
	Scene* scene = SceneItem::getScene();
	if (scene != nullptr) {
		UINT renderingSpace = DrawableAnimation::RenderingSpace::WorldSpace;
		mesh.setRenderingSpace(renderingSpace);
	}

	mesh.draw();
}

void Worm::TailPiece::setScale(float _scale)
{
	scale = _scale;
	mesh.setScale(scale);
}

void Worm::TailPiece::setup()
{
	mesh.load("bugTail.fbx");
}

bool Worm::TailPiece::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	return mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

Transformation Worm::TailPiece::getTransform()
{
	return mesh;
}
