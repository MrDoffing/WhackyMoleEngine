#include "pch.h"
#include "Worm.h"
#include "Graphics.h"
#include "IOHandler.h"

void Worm::_draw(const float4x4& matrix)
{
	if (m_localMarkForDeletion == false)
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
		//if (m_pathfinding.isLoaded())
		//{
		//	for (size_t i = 0; i < m_pathfinding->points.size(); i++)
		//	{
		//		Graphics::getInstance()->debugDraw_model("cube.fbx", m_pathfinding->points[i], DirectX::SimpleMath::Quaternion(), float3(0.15f), float3(1, 1, 0));
		//	}
		//}

		// show head trail (DEBUGGING)
		//for (size_t i = 0; i < m_transformHistory.size(); i++)
		//{
		//	Graphics::getInstance()->debugDraw_model("cube.fbx", m_transformHistory[i].getPosition(), m_transformHistory[i].getRotation(), float3(0.15f), float3(1, 1, 0));
		//}
	}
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
	}

	markForDeletion();

	size_t shardsToSpawn = m_shardsEaten;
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

		//shard->setDropId(std::stoi(std::to_string(Client::getInstance()->m_clientId) + std::to_string(m_networkId) + std::to_string(m_shardCount++)));
		shard->setDropId(0);
		shard->setOwnerId(Client::getInstance()->m_clientId);
		Client::getInstance()->addToClientMineralDropStream(shard);
	}
}

void Worm::onEat()
{
	m_mineralCount++;
	sf::Packet message = createObjectMessage(WM_Eat);
	broadcastMessage(message);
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

void Worm::setupWormParts(int pieceCount)
{
	m_wormPieceCount = pieceCount;
	m_wormPieces.resize(m_wormPieceCount);
	m_armaturePoints.resize(m_wormPieceCount + 1);
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		// Setup body
		if (i == 0)
			m_wormPieces[i].mesh.load("centipede_head.fbx");
		else if (i == m_wormPieceCount - 1)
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
			//m_wormPieces[i].legs[iLeg].walkSound.setSoundAttenuation(negativeExponentialAttenuation, 0.0f, 0.0f, false, 1.0f, 0.0f, 1.0f, 15.0f);
			//m_wormPieces[i].legs[iLeg].walkSound.setVolume(0.1f);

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
		int armatureIdx = (int)i + 1;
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

				//leg.walkSound.setPosition(leg.desiredTarget);
				//leg.walkSound.play();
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

void Worm::stateChange_Inactive()
{
	m_state = Inactive;
	m_targetShard.reset();
}

void Worm::stateChange_WaitingForPath(float3 position)
{
	goToPoint(position); // dig closer
	m_targetShard.reset();
}

void Worm::stateChange_SeekingDestination()
{
	m_targetShard.reset();
	m_state = SeekingDestination;
	m_activePointIndex = (int)m_pathfinding->points.size() - 1;

	if (isHost())
	{
		sf::Packet message = createObjectMessage(WM_SeekingDestination);
		message << m_desiredVelocity;
		message << m_pathfinding->points;
		broadcastMessage(message);
	}
}

void Worm::stateChange_ReachingShard(const std::shared_ptr<MineralShard>& shard)
{
	m_state = ReachingShard; // move to mouth range
	m_targetShard = shard;

	if (isHost())
	{
		sf::Packet message = createObjectMessage(WM_ReachingShard);
		message << m_desiredVelocity;
		message << m_targetShard->getPosition();
		broadcastMessage(message);
	}
}

void Worm::stateChange_EatingShard(const std::shared_ptr<MineralShard>& shard)
{
	m_state = EatingShard; // eat mineral
	m_targetShard = shard;

	if (isHost())
	{
		sf::Packet message = createObjectMessage(WM_EatingShard);
		broadcastMessage(message);
	}
}

void Worm::goToPoint(float3 position)
{
	m_pathfinding.clear();
	m_pathfinding.load(getPosition(), position, getScene()->m_mc.get(), m_pathfinding_timeout); // start thread to execute path
	m_state = WaitingForPath;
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

void Worm::moveTowardsTarget(float3 target, float3 destination, double dt)
{
	// velocity
	accelerateTowardsTarget(target, destination, dt);
	// position
	move(m_velocity * (float)dt);
	// rotation
	float3 tempUp = getScene()->m_mc->getDataFieldFlow(getPosition(), 2);
	float3 up = (tempUp.Length() == 0 ? float3::TransformNormal(float3::Up, getRotationMatrix()) : tempUp);
	up.Normalize();
	setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(createRotationMatrix(m_velocity, up)));
}

void Worm::onMessage(int type, sf::Packet& message)
{
	WormMessage state = (WormMessage)type;
	switch (state)
	{
	case WormMessage::WM_SeekingDestination: {
		m_state = WormState::SeekingDestination;
		message >> m_desiredVelocity;
		m_pathfinding_client.clear();
		message >> m_pathfinding_client;
		m_activePointIndex = (int)m_pathfinding_client.size() - 1;
		break;
	}
	case WormMessage::WM_ReachingShard: {
		m_state = WormState::ReachingShard;
		message >> m_desiredVelocity;
		message >> m_targetShard_client;
		break;
	}
	case WormMessage::WM_EatingShard: {
		m_state = WormState::EatingShard;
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
	case WormMessage::WM_Death: {
		markForDeletion();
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
	case WormMessage::WM_Eat: {
		m_mineralCount++;
		break;
	}
	}
}

DirectX::BoundingBox Worm::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Worm::update(double dt)
{
	if (m_localMarkForDeletion && (m_pathfinding.isEmpty() || m_pathfinding.isLoaded()))
		GameObject::markForDeletion(); // safe to delete object
	if (m_localMarkForDeletion == false)
	{
		if (IO::get()->keyPressed(DirectX::Keyboard::K)) {
			setupWormParts(m_wormPieceCount + 1);
		}
		if (IO::get()->keyPressed(DirectX::Keyboard::J)) {
			setupWormParts(m_wormPieceCount - 1);
		}
		if (IO::get()->keyDown(DirectX::Keyboard::M)) {
			reevaluateScale(m_wormScale + (float)dt * 0.2f);
		}
		if (IO::get()->keyDown(DirectX::Keyboard::N)) {
			reevaluateScale(m_wormScale - (float)dt * 0.2f);
		}

		Transformation previousTransform = *this;

		collectMessages();
		if (!isHost()) {
			// is client, emulate

			switch (m_state)
			{
			case Worm::Inactive:
				break;
			case Worm::WaitingForPath:
				break;
			case Worm::SeekingDestination: {
				if (m_pathfinding_client.size() > 0)
				{
					float3 target = m_pathfinding_client[m_activePointIndex];
					// Move towards target
					moveTowardsTarget(target, m_pathfinding_client[0], dt);
					// check distance to pathfinding point
					if ((target - getPosition()).Length() < m_checkpointDistance)
					{
						if (m_activePointIndex == 0)
							m_state = WormState::Inactive;
						else
							m_activePointIndex--; // next point in pathfinding
					}
				}
				break;
			}
			case Worm::ReachingShard: {
				float3 target = m_targetShard_client;
				// Move towards target
				moveTowardsTarget(target, target, dt);
				break;
			}
			case Worm::EatingShard:
				break;
			default:
				break;
			}

			// update worm parts
			updateWormParts(dt);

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

			switch (m_state)
			{
			case Worm::Inactive:
			{
				enum WormTarget {
					None,
					HostPlayer,
					Player,
					Shard
				} wormTarget = None;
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
						//if (shards[i]->isSleeping())
						//{
						float distance = (shards[i]->getPosition() - getPosition()).Length();
						if (distance < m_shardSmellRange) {
							float score = 30 * (1 - distance / m_shardSmellRange);
							if (score > bestScore) {
								bestScore = score;
								wormTarget = WormTarget::Shard;
								targetShard = shards[i];
							}
						}
						//}
					}
				}
				if (wormTarget == WormTarget::HostPlayer) {
					float3 target = getScene()->m_player.getPosition();
					m_desiredVelocity = m_desiredVelocity_huntPlayer;
					float distance = (target - getPosition()).Length();
					if (distance < m_attackingRange) {
						float damage = 15;
						// do damage
						getScene()->m_player.takeDamage(damage, Client::getInstance()->m_clientId, Client::getInstance()->m_clientId, NetShared::DamageType::Pickaxe);
						// go to attack state
						m_state = WormState::Attacking;

						if (isHost()) {
							sf::Packet message = createObjectMessage(WM_Attacked);
							message << damage;
							message << Client::getInstance()->m_clientId;
							broadcastMessage(message);
						}
					}
					else
						stateChange_WaitingForPath(target); // dig closer
				}
				else if (wormTarget == WormTarget::Player)
				{
					float3 target = targetPlayer->getPosition();
					m_desiredVelocity = m_desiredVelocity_huntPlayer;
					float distance = (target - getPosition()).Length();
					if (distance < m_attackingRange) {
						float damage = 15;
						// do damage
						//targetPlayer->takeDamage(damage);
						// go to attack state
						m_state = WormState::Attacking;

						if (isHost()) {
							sf::Packet message = createObjectMessage(WM_Attacked);
							message << damage;
							message << targetPlayer->getServerId();
							broadcastMessage(message);
						}
					}
					else
						stateChange_WaitingForPath(target); // dig closer
				}
				else if (wormTarget == WormTarget::Shard)
				{
					m_desiredVelocity = m_desiredVelocity_huntShard;
					float distance = (targetShard->getPosition() - getPosition()).Length();
					if (distance < m_eatingRange)
						stateChange_EatingShard(targetShard);// eat mineral
					if (distance < m_walkingRange)
						stateChange_ReachingShard(targetShard); // move closer to shard
					else
						stateChange_WaitingForPath(targetShard->getPosition()); // dig closer
				}
				else
				{
					// Idle
					// Go to random position
					m_desiredVelocity = m_desiredVelocity_idle;
					float3 rDir = RandomFloat3(-1, 1);
					rDir.Normalize();
					rDir *= RandomFloat(2, 5);
					float3 rPosition = getPosition() + rDir;
					if (getScene()->m_mc->isOnEdge(rPosition))
						stateChange_WaitingForPath(rPosition);
				}
			}
			break;
			case Worm::WaitingForPath:
				if (m_pathfinding.isLoaded())
				{
					if (m_pathfinding->points.size() > 0)
						stateChange_SeekingDestination();
					else
						stateChange_Inactive(); // no path
				}
				break;
			case Worm::SeekingDestination:
			{
				if (m_activePointIndex == -1) {
					stateChange_Inactive();
				}
				else {
					float3 target = m_pathfinding->points[m_activePointIndex];
					// Move towards target
					moveTowardsTarget(target, m_pathfinding->points[0], dt);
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
						if (m_activePointIndex == 0)
							stateChange_Inactive(); // destination reached
						else
							m_activePointIndex--; // next point in pathfinding
					}
				}
			}
			break;
			case Worm::ReachingShard:
			{
				if (m_targetShard->isLinked())
				{
					float3 target = m_targetShard->getPosition();
					if ((target - getPosition()).Length() < m_eatingRange)
						stateChange_EatingShard(m_targetShard); // eating shard
					else
					{
						// Move towards target
						moveTowardsTarget(target, target, dt);
					}
				}
				else
					stateChange_Inactive(); // shards was taken before eaten
			}
			break;
			case Worm::EatingShard:
			{
				if (m_targetShard->isLinked())
				{
					m_eatingTimer += (float)dt;
					if (m_eatingTimer >= m_eatTime)
					{
						onEat();

						// false claim mineral to make it dissappear
						Client::getInstance()->claimMineralDrop(m_targetShard->getDropId(), 0);
						m_targetShard->markForDeletion();
						m_shardsEaten++; // increment eaten shard count

						m_eatingTimer = 0; // reset timer
						stateChange_Inactive(); // finished eating
					}
				}
				else
					stateChange_Inactive(); // shards was taken before eaten
			}
			break;
			case Worm::Attacking:
				m_attackTimer += (float)dt;
				if (m_attackTimer >= m_attackTime)
				{
					m_attackTimer = 0; // reset timer
					stateChange_Inactive(); // finished attacking
				}
				break;
			}

			// update worm parts
			updateWormParts(dt);
		}

		// Update transform history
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

		// Update scale animation
		m_wormScale += (getDesiredScale() - m_wormScale) * (1 - pow(m_headSmoothFactor, (float)dt));
		reevaluateScale(m_wormScale);

		// imgui properties
		//if (ImGui::Begin("Worm Settings")) {
		//	ImGui::SliderFloat("Acceleration", &m_acceleration, 0, 1);
		//	ImGui::SliderFloat("Desired Velocity", &m_desiredVelocity, 0, 10);
		//}
		//ImGui::End();
	}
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

void Worm::markForDeletion()
{
	m_localMarkForDeletion = true;
}

Worm::Worm() : GameObject(Identifier::GetClassID<Worm>(), PhysicsType::Static)
{
	setupWormParts(m_wormPieceStartCount);
}
