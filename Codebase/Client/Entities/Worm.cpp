#include "pch.h"
#include "Worm.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Profiler.h"

void Worm::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_wormPieceCount; i++) {
		m_wormPieces[i].mesh.draw();
		if (i == 0)
			continue; // skip head legs
		for (size_t iLeg = 0; iLeg < 2; iLeg++)
		{
			m_wormPieces[i].legs[iLeg].leg.draw();
			m_wormPieces[i].legs[iLeg].claw.draw();
		}
	}

	// show pathfinding (DEBUGGING)
	//for (size_t i = 0; i < m_pathfinding_active.size(); i++)
	//	Graphics::getInstance()->debugDraw_model("cube.fbx", m_pathfinding_active[i], DirectX::SimpleMath::Quaternion(), float3(0.15f), float3(1, 1, 0));

	// show head trail (DEBUGGING)
	//for (size_t i = 0; i < m_transformHistory.size(); i++)
	//{
	//	Graphics::getInstance()->debugDraw_model("cube.fbx", m_transformHistory[i].getPosition(), m_transformHistory[i].getRotation(), float3(0.15f), float3(1, 1, 0));
	//}
}

void Worm::onDeath()
{
	if (isHost()) {
		// send death message
		sf::Packet message = createObjectMessage(WM_Death);
		broadcastMessage(message);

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

				getScene()->createNetworkGameObject(NetworkObjectIdentifier::NetworkClass::NOT_Worm, intersectionPosition, rotation);
				break;
			}
		}

		// Spawn shards
		size_t shardsToSpawn = m_mineralCount;
		for (size_t i = 0; i < shardsToSpawn; i++)
		{
			// spawn mineral shard
			std::shared_ptr<MineralShard> shard = getScene()->createGameObject<MineralShard>();
			shard->setPosition(getPosition());
			shard->lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
			shard->setScale(float3(1.f) * 1.5f);
			std::string particleMeshName = Mineral::s_mineralParticles[rand() % Mineral::s_mineralParticles.size()];
			float3 color = Mineral::s_mineralColors[rand() % Mineral::s_mineralColors.size()];
			shard->init(particleMeshName, color);
			float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
			force.Normalize();
			force *= 2.f;
			shard->addForce(force);

			shard->setDropId(std::stoi(std::to_string(Client::getInstance()->m_clientId) + std::to_string(0) + std::to_string(NetworkObjectIdentifier::getNetworkID()) + std::to_string(i)));
			shard->setOwnerId(Client::getInstance()->m_clientId);
			Client::getInstance()->addToClientMineralDropStream(shard);
		}
	}

	markForDeletion();
}

void Worm::onEat()
{
	m_mineralCount++;
	if (isHost())
	{
		sf::Packet message = createObjectMessage(WM_Eat);
		broadcastMessage(message);
		// false claim mineral to make it dissappear
		if (m_targetShard.get())
		{
			Client::getInstance()->claimMineralDrop(m_targetShard->getDropId(), 0);
			m_targetShard->markForDeletion();
			m_targetShard.reset();
		}
	}
}

void Worm::onAttack()
{
	m_attackTimer = m_attackTime;
}

bool Worm::mayAttack() const
{
	return m_attackTimer == 0;
}

void Worm::calcPath(float3 startPosition, float3 endPosition)
{
	if (m_pathRequestId != 0)
		getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
	m_pathRequestId = getScene()->m_pathfindingManager.pushPathRequest(startPosition, endPosition, m_pathfinding_timeout);
}

void Worm::evaluateGoal()
{
	enum WormTarget {
		None,
		HostPlayer,
		Player,
		Shard
	} wormTarget = None;
	WormState desiredWormState = Idle;
	std::shared_ptr<EnemyPlayer> targetPlayer;
	std::shared_ptr<MineralShard> targetShard;
	float bestScore = 0;
	// host player
	{
		float distance = (getScene()->m_player.getPosition() - getPosition()).Length();
		if (distance < m_shardSmellRange) {
			int inventory = Client::getInstance()->m_playerScoreInventory;
			float score = -1;
			if (inventory > 30)
				score = inventory * (1 - distance / m_shardSmellRange);
			if (score > bestScore)
			{
				bestScore = score;
				wormTarget = WormTarget::HostPlayer;
				desiredWormState = WormState::HuntingHost;
			}
		}
	}
	// Enemy players
	const std::vector<std::shared_ptr<EnemyPlayer>>& enemyPlayers = getScene()->m_enemyDummies;
	const std::vector<ServerToClient::ScoreBoardData>& playerStats = Client::getInstance()->m_playerStats;
	for (size_t ipl = 0; ipl < enemyPlayers.size(); ipl++)
	{
		float distance = (enemyPlayers[ipl]->getPosition() - getPosition()).Length();
		if (distance < m_shardSmellRange) {
			int sid = enemyPlayers[ipl]->getServerId();
			for (size_t ists = 0; ists < playerStats.size(); ists++)
			{
				if (playerStats[ists].id == sid) {
					// calc score
					int inventory = playerStats[ists].inventory;
					float score = -1;
					if (inventory > 30)
						score = inventory * (1 - distance / m_shardSmellRange);
					if (score > bestScore)
					{
						bestScore = score;
						wormTarget = WormTarget::Player;
						desiredWormState = WormState::HuntingPlayer;
						targetPlayer = enemyPlayers[ipl];
					}
					break;
				}
			}
		}
	}
	// shards
	if (m_mineralCount < m_mineralCapacity) // worm isnt full of minerals
	{
		const std::vector<std::shared_ptr<MineralShard>>& shards = *getScene()->getGameObjects<MineralShard>();
		for (size_t i = 0; i < shards.size(); i++)
		{
			if (!shards[i]->isTargetForBug() || shards[i].get() == m_targetShard.get())
			{
				float distance = (shards[i]->getPosition() - getPosition()).Length();
				if (distance < m_shardSmellRange) {
					float score = 30 * (1 - distance / m_shardSmellRange);
					if (score > bestScore) {
						bestScore = score;
						wormTarget = WormTarget::Shard;
						desiredWormState = WormState::HuntingShard;
						targetShard = shards[i];
					}
				}
			}
		}
	}

	bool changeState = false;
	if (desiredWormState == HuntingShard && m_state == HuntingShard && m_targetShard.get() != targetShard.get())
		changeState = true;
	else if (desiredWormState == HuntingPlayer && m_state == HuntingPlayer && m_targetPlayer.get() != targetPlayer.get())
		changeState = true;
	else if (desiredWormState != m_state)
		changeState = true;
	if (changeState) {
		if (m_targetShard.get())
			m_targetShard->markAsBugTarget(false);
		m_targetShard.reset();
		m_targetPlayer.reset();
		switch (desiredWormState)
		{
		case Worm::Idle:
			break;
		case Worm::HuntingShard:
			m_targetShard = targetShard;
			m_targetShard->markAsBugTarget(true);
			break;
		case Worm::HuntingPlayer:
			m_targetPlayer = targetPlayer;
			break;
		case Worm::HuntingHost:
			break;
		}

		Worm::changeState(desiredWormState);
	}
}

bool Worm::traversePathfinding(double dt)
{
	if (m_activePointIndex == -1 || m_pathfinding_active.size() == 0) {
		m_velocity -= m_velocity * pow(m_deacceleration, (float)dt);
	}
	else {
		float3 target = m_pathfinding_active[m_activePointIndex];
		// Move towards target
		accelerateTowardsTarget(target, m_pathfinding_active.back(), dt);
		// check distance to pathfinding point
		if ((target - getPosition()).Length() < m_checkpointDistance)
		{
			// destroy terrain
			if (getScene()->m_mc->isInGround(target))
			{
				float destructionRadius = getDestructionRadius();
				getScene()->m_mc->destroySphere(getPosition(), destructionRadius);
				// sync destruction
				NetShared::Explosion exp;
				exp.position = getPosition();
				exp.radius = destructionRadius;
				Client::getInstance()->addExplosion(exp);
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
		// Setup body
		if (i == 0) // first
			m_wormPieces[i].mesh.load("centipede_head.fbx");
		else if (i == m_wormPieceCount - 1) // last
			m_wormPieces[i].mesh.load("centipede_tail.fbx");
		else
			m_wormPieces[i].mesh.load("centipede_body.fbx");
		m_wormPieces[i].mesh.setScale(m_wormScale);
		// Setup legs
		for (size_t iLeg = 0; iLeg < 2; iLeg++)
		{
			m_wormPieces[i].legs[iLeg].leg.load("centipede_leg.fbx");
			m_wormPieces[i].legs[iLeg].leg.setScale(m_wormScale);
			m_wormPieces[i].legs[iLeg].claw.load("centipede_claw.fbx");
			m_wormPieces[i].legs[iLeg].claw.setScale(m_wormScale);

			//m_wormPieces[i].legs[iLeg].walkSound.createSound("click");
			//m_wormPieces[i].legs[iLeg].walkSound.setOcclusionMuffle(0.5f, 0.5f);
			//m_wormPieces[i].legs[iLeg].walkSound.setSoundAttenuation(customNegativeExponentialAttenuation, 3, 5, false, 1.0f, 0.0f, 1.0f, 15.0f);
			//m_wormPieces[i].legs[iLeg].walkSound.setVolume(0.35f);

		}
		m_wormPieces[i].legs[0].legOffset = float3(0.68f, -0.2f, 0);
		m_wormPieces[i].legs[0].desiredDirection = float3(1, 0, 0);
		m_wormPieces[i].legs[0].desiredDirection.Normalize();
		m_wormPieces[i].legs[1].legOffset = float3(-0.68f, -0.2f, 0);
		m_wormPieces[i].legs[1].desiredDirection = float3(-1, 0, 0);
		m_wormPieces[i].legs[1].desiredDirection.Normalize();
	}
}

void Worm::updateWormParts(double dt)
{
	if (m_transformHistory.size() == 0)
		return;

	// simulate worm points
	float partSize = 1.5f * m_wormScale * 0.85f;
	float interpolation = (1 - pow(m_headSmoothFactor, (float)dt));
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
	{
		// body position
		size_t armatureIdx = i + 1;
		float3 midPoint = (m_armaturePoints[armatureIdx - 1].getPosition() + m_armaturePoints[armatureIdx].getPosition()) / 2;
		m_wormPieces[i].mesh.setPosition(midPoint);
		// body rotation
		float3 forward = m_armaturePoints[armatureIdx - 1].getPosition() - m_armaturePoints[armatureIdx].getPosition();
		forward.Normalize();
		float3 up = float3::TransformNormal(float3::Up, m_armaturePoints[armatureIdx].getRotationMatrix());
		m_wormPieces[i].mesh.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(createRotationMatrix(forward, up)));
		// Damage wiggle animation
		if (forward.Length() > 0)
		{
			// Worm Wiggle Animation Graph https://www.desmos.com/calculator/iyrowkbgx0
			float pi = DirectX::XM_PI;
			float x = m_wormPieces[i].damageAnimation;
			float waveIntensity = pow(1.f - x, 3.f);
			float angleOffset = sin(x * pi * 0.5f * m_damageWiggleWaves) * waveIntensity * m_damageWiggleAngleIntensity;
			m_wormPieces[i].mesh.rotateByAxis(forward, angleOffset);
		}

		// legs
		if (i == 0 || i == m_wormPieceCount - 1)
			continue; // skip head and tail legs
		for (size_t iLeg = 0; iLeg < 2; iLeg++)
		{
			WormPiece::WormLeg& leg = m_wormPieces[i].legs[iLeg];

			float backLegLength = 0.85f * m_wormScale;
			float clawLength = 0.85f * m_wormScale;
			float legLengthMax = backLegLength + clawLength;
			float legLengthMin = abs(backLegLength - clawLength);
			float3 legPos = float3::Transform(leg.legOffset, m_wormPieces[i].mesh.getMatrix());
			float3 legRay = float3::TransformNormal(float3::Up, m_wormPieces[i].mesh.getMatrix());
			legRay.Normalize();
			float3 rayOut = float3::TransformNormal(leg.desiredDirection, m_wormPieces[i].mesh.getMatrix());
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

				/*leg.walkSound.setPosition(leg.desiredTarget);
				leg.walkSound.play();*/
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

					float3 bodyUpVec = float3::TransformNormal(float3::Up, m_wormPieces[i].mesh.getMatrix());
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
				float3 bodyUp = float3::Transform(float3(0, 1, 0), m_wormPieces[i].mesh.getRotationMatrix());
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
	}

	// damage animation
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		m_wormPieces[i].damageAnimation = min(m_wormPieces[i].damageAnimation + (float)dt / m_damageAnimationLength, 1);
		float animationFactor = (float)pow(m_wormPieces[i].damageAnimation - 1, 2);
		m_wormPieces[i].mesh.setColor(Lerp(m_bodyColor, m_damagedBodyColor, animationFactor));

		float pi = DirectX::XM_PI;
		float x = m_wormPieces[i].damageAnimation;
		float waveIntensity = 1.f / (x + 1) * pow(1.f - x, 2.f);
		float angleOffset = sin(x * pi * 0.5f * m_damageWiggleWaves) * waveIntensity;
	}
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
	{
		// Setup body
		m_wormPieces[i].mesh.setScale(m_wormScale);
		// Setup legs
		for (size_t iLeg = 0; iLeg < 2; iLeg++)
		{
			m_wormPieces[i].legs[iLeg].leg.setScale(m_wormScale);
			m_wormPieces[i].legs[iLeg].claw.setScale(m_wormScale);
		}
	}
}

void Worm::accelerateTowardsTarget(float3 target, float3 destination, double dt)
{
	float velSpeed = m_velocity.Length();
	float3 velDir = m_velocity;
	velDir.Normalize();
	float3 desiredVelocity = target - getPosition();
	desiredVelocity.Normalize();
	desiredVelocity *= m_desiredVelocity; // desired speed
	desiredVelocity *= Clamp<float>((getPosition() - destination).Length(), 0, 1); // slowdown speed at destination
	float acceleration = (m_velocity.Length() < desiredVelocity.Length() ? m_acceleration : m_deacceleration); // deaccelerate faster than accelerate
	m_velocity += (desiredVelocity - m_velocity) * pow(acceleration, (float)dt);
}

void Worm::updateDataFlowRotation()
{
	float3 tempUp = getScene()->m_mc->getDataFieldFlow(getPosition(), 2);
	float3 up = (tempUp.Length() == 0 ? float3::TransformNormal(float3::Up, getRotationMatrix()) : tempUp);
	up.Normalize();
	setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(createRotationMatrix(m_velocity, up)));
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
	case Worm::HuntingHost:
		m_desiredVelocity = m_desiredVelocity_huntPlayer;
		break;
	}
}

void Worm::changeState(WormState state)
{
	setSpeed(state);

	m_pathfinding_active.clear();
	m_activePointIndex = -1;
	getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
	m_pathRequestId = 0;
	m_state = state;

	if (isHost())
	{
		sf::Packet message = createObjectMessage(WM_StateChange);
		message << m_state;
		broadcastMessage(message);
	}
}

void Worm::onMessage(int type, sf::Packet& message)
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
		message >> pathPoints;
		// append path
		m_pathfinding_active.insert(m_pathfinding_active.end(), pathPoints.begin(), pathPoints.end());
		if (m_activePointIndex != -1)
			m_pathfinding_active.erase(m_pathfinding_active.begin(), m_pathfinding_active.begin() + m_activePointIndex); // erase traversed path
		m_activePointIndex = 0;
		break;
	}
	case WormMessage::WM_Death: {
		onDeath();
		break;
	}
	case WormMessage::WM_Eat: {
		onEat();
		break;
	}
	case WormMessage::WM_ToHost_DamageRay: {
		if (isHost()) {
			float damage;
			int bodyIndex;
			message >> damage >> bodyIndex;
			m_wormPieces[bodyIndex].damageAnimation = 0;
			doDamage(damage);
		}
		break;
	}
	case WormMessage::WM_DamageRay: {
		float damage;
		int bodyIndex;
		message >> damage >> bodyIndex;
		m_wormPieces[bodyIndex].damageAnimation = 0;
		break;
	}
	case WormMessage::WM_ToHost_DamageSphere: {
		if (isHost()) {
			float damage;
			std::vector<int> bodyHits;
			message >> damage >> bodyHits;
			for (size_t i = 0; i < bodyHits.size(); i++)
				m_wormPieces[bodyHits[i]].damageAnimation = 0;
			doDamage(damage);
		}
		break;
	}
	case WormMessage::WM_DamageSphere: {
		float damage;
		std::vector<int> bodyHits;
		message >> damage >> bodyHits;
		for (size_t i = 0; i < bodyHits.size(); i++)
			m_wormPieces[bodyHits[i]].damageAnimation = 0;
		break;
	}
	case WormMessage::WM_Attacked: {
		float damage;
		int serverId;
		message >> damage >> serverId;
		if (Client::getInstance()->m_clientId == serverId) {
			// is host
			getScene()->m_player.takeDamage(damage, Client::getInstance()->m_clientId, Client::getInstance()->m_clientId, NetShared::DamageType::Pickaxe);
		}
		else {
			// is enemy player
			//const std::vector<std::shared_ptr<EnemyPlayer>>& enemyPlayers = *getScene()->getGameObjects<EnemyPlayer>();
			//for (size_t i = 0; i < enemyPlayers.size(); i++)
			//{
			//	if (enemyPlayers[i]->getServerId() == serverId) {
			//		targetPlayer->takeDamage(damage);
			//		break;
			//	}
			//}
		}
		break;
	}
	}

	//WormMessage state = (WormMessage)type;
	//switch (state)
	//{
	//case WormMessage::WM_SeekingDestination: {
	//	m_state = WormState::SeekingDestination;
	//	message >> m_desiredVelocity;
	//	m_pathfinding_client.clear();
	//	message >> m_pathfinding_client;
	//	m_activePointIndex = (int)m_pathfinding_client.size() - 1;
	//	break;
	//}
	//case WormMessage::WM_ReachingShard: {
	//	m_state = WormState::ReachingShard;
	//	message >> m_desiredVelocity;
	//	message >> m_targetShard_client;
	//	break;
	//}
	//case WormMessage::WM_EatingShard: {
	//	m_state = WormState::EatingShard;
	//	break;
	//}
	//case WormMessage::WM_ToHost_DamageRay: {
	//	if (isHost()) {
	//		float damage;
	//		int bodyIndex;
	//		message >> damage >> bodyIndex;
	//		m_wormPieces[bodyIndex].damageAnimation = 0;
	//		doDamage(damage);
	//	}
	//	break;
	//}
	//case WormMessage::WM_DamageRay: {
	//	float damage;
	//	int bodyIndex;
	//	message >> damage >> bodyIndex;
	//	m_wormPieces[bodyIndex].damageAnimation = 0;
	//	break;
	//}
	//case WormMessage::WM_ToHost_DamageSphere: {
	//	if (isHost()) {
	//		float damage;
	//		std::vector<int> bodyHits;
	//		message >> damage >> bodyHits;
	//		for (size_t i = 0; i < bodyHits.size(); i++)
	//			m_wormPieces[bodyHits[i]].damageAnimation = 0;
	//		doDamage(damage);
	//	}
	//	break;
	//}
	//case WormMessage::WM_DamageSphere: {
	//	float damage;
	//	std::vector<int> bodyHits;
	//	message >> damage >> bodyHits;
	//	for (size_t i = 0; i < bodyHits.size(); i++)
	//		m_wormPieces[bodyHits[i]].damageAnimation = 0;
	//	break;
	//}
	//case WormMessage::WM_Death: {
	//	markForDeletion();
	//	break;
	//}
	//case WormMessage::WM_Attacked: {
	//	float damage;
	//	int serverId;
	//	message >> damage >> serverId;
	//	if (Client::getInstance()->m_clientId == serverId) {
	//		// is host
	//		getScene()->m_player.takeDamage(damage, Client::getInstance()->m_clientId, Client::getInstance()->m_clientId, NetShared::DamageType::Pickaxe);
	//	}
	//	else {
	//		// is enemy player
	//		//const std::vector<std::shared_ptr<EnemyPlayer>>& enemyPlayers = *getScene()->getGameObjects<EnemyPlayer>();
	//		//for (size_t i = 0; i < enemyPlayers.size(); i++)
	//		//{
	//		//	if (enemyPlayers[i]->getServerId() == serverId) {
	//		//		targetPlayer->takeDamage(damage);
	//		//		break;
	//		//	}
	//		//}
	//	}
	//	break;
	//}
	//case WormMessage::WM_Eat: {
	//	m_mineralCount++;
	//	break;
	//}
	//}
}

DirectX::BoundingBox Worm::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Worm::update(double dt)
{
	Profiler::start("Bug");
	Transformation previousTransform = *this;

	collectMessages();
	if (!isHost()) {
		// is client, emulate

		//switch (m_state)
		//{
		//case Worm::Inactive:
		//	break;
		//case Worm::WaitingForPath:
		//	break;
		//case Worm::SeekingDestination: {
		//	if (m_pathfinding_client.size() > 0)
		//	{
		//		float3 target = m_pathfinding_client[m_activePointIndex];
		//		// Move towards target
		//		moveTowardsTarget(target, m_pathfinding_client[0], dt);
		//		// check distance to pathfinding point
		//		if ((target - getPosition()).Length() < m_checkpointDistance)
		//		{
		//			if (m_activePointIndex == 0)
		//				m_state = WormState::Inactive;
		//			else
		//				m_activePointIndex--; // next point in pathfinding
		//		}
		//	}
		//	break;
		//}
		//case Worm::ReachingShard: {
		//	float3 target = m_targetShard_client;
		//	// Move towards target
		//	moveTowardsTarget(target, target, dt);
		//	break;
		//}
		//case Worm::EatingShard:
		//	break;
		//default:
		//	break;
		//}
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
				sf::Packet message = createObjectMessage(WM_Path);
				message << pathPoints;
				broadcastMessage(message);
			}
		}

		Profiler::start("evaluateGoal");
		evaluateGoal();
		Profiler::stop();

		Profiler::start("state");
		switch (m_state)
		{
		case Worm::Idle: {
			m_desiredVelocity = m_desiredVelocity_idle;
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
				int remainingPathNodes = m_pathfinding_active.size() - m_activePointIndex;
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
			m_desiredVelocity = m_desiredVelocity_huntShard;
			float3 target = m_targetShard->getPosition();
			if (m_activePointIndex == -1 && m_pathRequestId == 0) // No path
			{
				bool withinRange = ((target - getPosition()).Length() < m_eatingRange);
				if (withinRange) {
					// eat
					m_eatingTimer += (float)dt;
					if (m_eatingTimer >= m_eatTime) {
						m_eatingTimer = 0;
						onEat();
						changeState(WormState::Idle); // finished eating
					}
				}
				else {
					// find
					calcPath(getPosition(), target);
				}
			}
			break;
		}
		case Worm::HuntingPlayer:
		case Worm::HuntingHost: {
			m_desiredVelocity = m_desiredVelocity_huntPlayer;
			float3 target = (m_state == HuntingPlayer ? m_targetPlayer->getPosition() : getScene()->m_player.getPosition());
			float distance = (target - getPosition()).Length();
			bool withinAttackRange = (distance < m_attackingRange);
			if (withinAttackRange)
			{
				if (mayAttack())
				{
					int clientID = 0;
					if (m_state == HuntingPlayer)
					{
						clientID = m_targetPlayer->getServerId();
					}
					else if (m_state == HuntingHost)
					{
						clientID = Client::getInstance()->m_clientId;
						// do damage
						getScene()->m_player.takeDamage(m_attackDamage, Client::getInstance()->m_clientId, Client::getInstance()->m_clientId, NetShared::DamageType::Pickaxe);
					}
					// attack
					onAttack();
					// send attack message
					sf::Packet message = createObjectMessage(WM_Attacked);
					message << m_attackDamage;
					message << clientID;
					broadcastMessage(message);
				}
			}
			if (m_activePointIndex == -1 && m_pathRequestId == 0) // no path
			{
				bool validPosition = (getScene()->m_mc->isInGround(target) || getScene()->m_mc->isOnEdge(target));
				if (validPosition && (getPosition() - target).Length() > m_attackingRange) // out of range
					calcPath(getPosition(), target);
			}
			else if (m_activePointIndex != -1 && m_pathRequestId == 0) // have path
			{
				bool validPosition = (getScene()->m_mc->isInGround(target) || getScene()->m_mc->isOnEdge(target));
				if (validPosition && (m_pathfinding_active.back() - target).Length() > m_attackingRange) // destination is out of reach
					calcPath(m_pathfinding_active.back(), target);
			}
			break;
		}
		}
		Profiler::stop();
	}

	// Update scale animation
	m_wormScale += (getDesiredScale() - m_wormScale) * (1 - pow(m_headSmoothFactor, (float)dt));
	reevaluateScale(m_wormScale);

	// update attack timer
	m_attackTimer = max(m_attackTimer - (float)dt, 0);

	// position
	Profiler::start("traverse pathfinding");
	traversePathfinding(dt);
	Profiler::stop();
	move(m_velocity * (float)dt);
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

bool Worm::damageRay(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal, float damage)
{
	int bodyIndex = -1;
	for (size_t i = 0; i < m_wormPieceCount; i++)
		if (m_wormPieces[i].mesh.raycast(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal))
			bodyIndex = (int)i;
	if (bodyIndex != -1) {
		m_wormPieces[bodyIndex].damageAnimation = 0;

		if (isHost())
		{
			doDamage(damage);
			sf::Packet message = createObjectMessage(WM_DamageRay);
			message << damage;
			message << bodyIndex;
			broadcastMessage(message);
		}
		else
		{
			sf::Packet message = createObjectMessage(WM_ToHost_DamageRay);
			message << damage;
			message << bodyIndex;
			broadcastMessage(message);
		}

		return true;
	}
	return false;
}

void Worm::damageSphere(float3 spherePosition, float sphereRadius, float damage)
{
	damage /= m_wormPieceCount; // scale damage

	std::vector<int> bodyHits;
	bool anyHit = false;
	float damageSum = 0;
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		float distance = (spherePosition - m_wormPieces[i].mesh.getPosition()).Length();
		float bodyRadius = m_wormPieces[i].mesh.getScale().x;
		if (distance < sphereRadius + bodyRadius)
		{
			m_wormPieces[i].damageAnimation = 0;
			bodyHits.push_back((int)i);
			damageSum += damage;
			anyHit = true;
		}
	}
	if (anyHit) {

		if (isHost())
		{
			// send damage message
			sf::Packet message = createObjectMessage(WM_DamageSphere);
			message << damageSum;
			message << bodyHits;
			broadcastMessage(message);
			// do damage and send death message if died
			doDamage(damageSum);
		}
		else {
			sf::Packet message = createObjectMessage(WM_ToHost_DamageSphere);
			message << damageSum;
			message << bodyHits;
			broadcastMessage(message);
		}
	}
}

void Worm::doDamage(float damage)
{
	m_health = Clamp<float>(m_health - damage, 0, m_maxHealth);
	if (m_health == 0)
		onDeath();
}

void Worm::onDestruction()
{
	getScene()->m_pathfindingManager.deletePathRequest(m_pathRequestId);
}

Worm::Worm() : GameObject(Identifier::GetClassID<Worm>(), PhysicsType::Static)
{
	setupWormParts(m_wormPieceStartCount);
}
