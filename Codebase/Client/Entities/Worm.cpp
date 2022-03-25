#include "pch.h"
#include "Worm.h"
#include "Graphics.h"
#include "IOHandler.h"

void Worm::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_wormPieces; i++)
	{
		m_meshPieces[i].draw();
	}
	if (m_pathfinding.isLoaded())
	{
		for (size_t i = 0; i < m_pathfinding->points.size(); i++)
		{
			Graphics::getInstance()->debugDraw_model("cube.fbx", m_pathfinding->points[i], DirectX::SimpleMath::Quaternion(), float3(0.15f), float3(1, 1, 0));
		}
	}
}

void Worm::updateWormParts()
{
	m_meshPieces[0].setPosition(getPosition());
	m_meshPieces[0].setRotation(getRotation());
	for (size_t i = 1; i < m_wormPieces; i++)
	{
		float f = (float)i / (m_wormPieces - 1);
		float3 toNext = m_meshPieces[i - 1].getPosition() - m_meshPieces[i].getPosition();
		toNext.Normalize();
		m_meshPieces[i].setPosition(m_meshPieces[i - 1].getPosition() - toNext * m_meshPieces[i - 1].getScale().x);
		m_meshPieces[i].lookTo(toNext);
	}
}

void Worm::goToPoint(float3 position)
{
	m_pathfinding.clear();
	m_pathfinding.load(getPosition(), position, getScene()->m_mc.get()); // start thread to execute path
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

DirectX::BoundingBox Worm::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Worm::update(double dt)
{
	if (IO::keyPressed(DirectX::Keyboard::F))
	{
		float3 rayPos = Graphics::getInstance()->getActiveCamera().getPosition();
		float3 rayDir = Graphics::getInstance()->getActiveCamera().getForward();
		float3 intersectionPos, intersectionNormal;
		float distance = 100;
		if (getScene()->m_mc->raycast(rayPos, rayDir, distance, intersectionPos, intersectionNormal)) {
			goToPoint(intersectionPos);
			getScene()->m_mc->beginPathfinding(getPosition(), intersectionPos);
		}
	}

	switch (m_state)
	{
	case Worm::Inactive:
	{
		const std::vector<std::shared_ptr<MineralShard>>& shards = *getScene()->getGameObjects<MineralShard>();
		float3 target;
		float closestDistance = -1;
		for (size_t i = 0; i < shards.size(); i++)
		{
			if (shards[i]->isSleeping())
			{
				float distance = (shards[i]->getPosition() - getPosition()).Length();
				if (distance < m_shardSmellRange && (closestDistance == -1 || distance < closestDistance))
				{
					closestDistance = distance;
					target = shards[i]->getPosition();
					m_targetShard = shards[i];
				}
			}
		}
		if (closestDistance != -1)
		{
			m_desiredVelocity = m_desiredVelocity_huntShard;
			if (closestDistance < m_eatingRange)
				m_state = EatingShard; // eat mineral
			if (closestDistance < m_walkingRange)
				m_state = ReachingShard; // move to mouth range
			else
			{
				goToPoint(target); // dig closer
				m_targetShard.reset();
			}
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
			if (getScene()->m_mc->isInGround(rPosition))
				goToPoint(rPosition);
		}
	}
	break;
	case Worm::WaitingForPath:
		if (m_pathfinding.isLoaded()) {
			m_activePointIndex = (int)m_pathfinding->points.size() - 1;
			m_state = SeekingDestination;
		}
		break;
	case Worm::SeekingDestination:
	{
		float3 target = m_pathfinding->points[m_activePointIndex];
		// Move towards target
		accelerateTowardsTarget(target, m_pathfinding->points[0], dt);
		move(m_velocity * (float)dt);
		lookTo(m_velocity);
		// check distance to pathfinding point
		if ((target - getPosition()).Length() < m_checkpointDistance)
		{
			if (m_activePointIndex == 0)
				m_state = Inactive;
			else
				m_activePointIndex--; // next point in pathfinding
		}
		// destroy terrain
		m_movedDistance += (m_velocity * (float)dt).Length();
		if (m_movedDistance > m_distanceUntilDig)
		{
			m_movedDistance -= m_distanceUntilDig;
			getScene()->m_mc->destroySphere(getPosition(), m_destructionRadius);
		}
	}
	break;
	case Worm::ReachingShard:
	{
		if (m_targetShard->isLinked())
		{
			float3 target = m_targetShard->getPosition();
			if ((target - getPosition()).Length() < m_eatingRange)
				m_state = EatingShard; // eating range
			else
			{
				// Move towards target
				accelerateTowardsTarget(target, target, dt);
				move(m_velocity * (float)dt);
				lookTo(m_velocity);
			}
		}
		else
		{
			m_targetShard.reset();
			m_state = Inactive; // shards was taken before eaten
		}
	}
	break;
	case Worm::EatingShard:
	{
		if (m_targetShard->isLinked())
		{
			m_eatingTimer += (float)dt;
			if (m_eatingTimer >= m_eatTime)
			{
				m_eatingTimer = 0; // reset timer
				m_targetShard->markForDeletion(); // delete shard
				m_state = Inactive; // finished eating
			}
		}
		else
		{
			m_targetShard.reset();
			m_state = Inactive; // shards was taken before eaten
		}
	}
	break;
	}

	// update worm parts
	updateWormParts();

	// imgui properties
	//if (ImGui::Begin("Worm Settings")) {
	//	ImGui::SliderFloat("Acceleration", &m_acceleration, 0, 1);
	//	ImGui::SliderFloat("Desired Velocity", &m_desiredVelocity, 0, 10);
	//}
	//ImGui::End();

}

Worm::Worm() : GameObject(Identifier::GetClassID<Worm>(), PhysicsType::Static)
{
	for (size_t i = 0; i < m_wormPieces; i++)
	{
		m_meshPieces[i].load("sphere.fbx");
		m_meshPieces[i].setColor(float3(184 / 255.f, 66 / 255.f, 66 / 255.f));

		float f = (float)i / (m_wormPieces - 1);
		m_meshPieces[i].setScale(Lerp(m_wormScaleRange.x, m_wormScaleRange.y, f));
	}
}
