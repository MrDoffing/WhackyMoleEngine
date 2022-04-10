#include "pch.h"
#include "SmallWorm.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Worm.h"

void SmallWorm::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_wormPieceCount; i++) {
		m_wormPieces[i].mesh.draw();
		if (i == 0 || i == m_wormPieceCount - 1)
			continue; // skip head and tail legs
		for (size_t iLeg = 0; iLeg < 2; iLeg++)
		{
			m_wormPieces[i].legs[iLeg].leg.draw();
			m_wormPieces[i].legs[iLeg].claw.draw();
		}
	}

	// show pathfinding(DEBUGGING)
	//if (m_pathfinding.isLoaded())
	//	for (size_t i = 0; i < m_pathfinding->points.size(); i++)
	//		Graphics::getInstance()->debugDraw_model("cube.fbx", m_pathfinding->points[i], DirectX::SimpleMath::Quaternion(), float3(0.07f), float3(1, 1, 0));

	//float height = 0.4f;
	//float r = 0.02;
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float4x4::CreateTranslation(float3(height / 2, 0, 0)) * float4x4::CreateScale(float3(height / 2, r, r)) * matrix, float3(1, 0, 0));
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float4x4::CreateTranslation(float3(0, height / 2, 0)) * float4x4::CreateScale(float3(r, height / 2, r)) * matrix, float3(0, 1, 0));
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float4x4::CreateTranslation(float3(0, 0, height / 2)) * float4x4::CreateScale(float3(r, r, height / 2)) * matrix, float3(0, 0, 1));
	//Graphics::getInstance()->debugDraw_model("sphere.fbx", getPosition() + m_left * 0.25f, DirectX::SimpleMath::Quaternion(), float3(0.05f), float3(1, 0, 1));

}

void SmallWorm::updateWormParts(double dt)
{
	// simulate worm points
	float partSize = 1.5f * m_wormScale * 0.85f;
	float interpolation = (1 - pow(m_headSmoothFactor, (float)dt));
	for (size_t i = 0; i < m_wormPieceCount + 1; i++)
	{
		// Position
		float3 toNext;
		if (i == 0) {
			toNext = float3::TransformNormal(float3(0, 0, 1), getRotationMatrix());
			float3 desiredPosition = getPosition();
			m_armaturePoints[i].setPosition(Lerp(m_armaturePoints[i].getPosition(), desiredPosition, interpolation));
		}
		else {
			float dist = partSize;
			toNext = m_armaturePoints[i - 1].getPosition() - m_armaturePoints[i].getPosition();
			toNext.Normalize();
			m_armaturePoints[i].setPosition(m_armaturePoints[i - 1].getPosition() - toNext * dist);
		}
		// Rotation
		float3 forward = toNext;
		forward.Normalize();
		float3 up = getScene()->m_mc->getDataFieldFlow(m_armaturePoints[i].getPosition(), 2);
		if (up.Length() == 0)
			up = float3::TransformNormal(float3::Up, getRotationMatrix());
		else
			up.Normalize();
		float3 right = up.Cross(forward);
		right.Normalize();
		up = forward.Cross(right);
		up.Normalize();
		float4x4 desiredRotMat(right, up, forward);
		float4x4 rotMat = interpolateRotationMatrices(m_armaturePoints[i].getRotationMatrix(), desiredRotMat, interpolation);
		m_armaturePoints[i].setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotMat));
	}

	// place mesh parts on armature
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		// body
		int armatureIdx = i + 1;
		float3 midPoint = (m_armaturePoints[armatureIdx - 1].getPosition() + m_armaturePoints[armatureIdx].getPosition()) / 2;
		m_wormPieces[i].mesh.setPosition(midPoint);
		m_wormPieces[i].mesh.setRotation(m_armaturePoints[armatureIdx].getRotation());

		if (i == 0 || i == m_wormPieceCount - 1)
			continue; // skip head and tail legs
		for (size_t iLeg = 0; iLeg < 2; iLeg++)
		{
			WormPiece::WormLeg& leg = m_wormPieces[i].legs[iLeg];

			// find leg position
			//float backLegLength = 0.85f * m_wormScale;
			//float clawLength = 0.85f * m_wormScale;
			//float legLengthMax = backLegLength + clawLength;
			//float legLengthMin = abs(backLegLength - clawLength);
			//float3 legPos = float3::Transform(leg.legOffset, m_wormPieces[i].mesh.getMatrix());
			//float3 legRay = float3::TransformNormal(leg.desiredDirection, m_wormPieces[i].mesh.getMatrix());
			//legRay.Normalize();
			//float distanceThreshold = (legLengthMax - legLengthMin) * 0.7f;
			//float3 desiredTarget = legPos + legRay * ((legLengthMax + legLengthMin) / 2);
			//float distanceFromDesired = (desiredTarget - leg.desiredTarget).Length();
			//float distanceToTarget = (leg.desiredTarget - legPos).Length();
			//if (distanceToTarget < legLengthMin || distanceToTarget > legLengthMax) // is out of reach
			//{
			//	// find new leg target
			//	float rayDist = legLengthMax;
			//	float3 intersectionPosition, intersectionNormal;
			//	if (getScene()->m_mc->shortRaycast(legPos, legRay, rayDist, intersectionPosition, intersectionNormal))
			//		leg.desiredTarget = intersectionPosition;
			//	else
			//		leg.desiredTarget = desiredTarget; // no target (default placement)
			//}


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
}

void SmallWorm::setupWormPieces()
{
	for (size_t i = 0; i < m_wormPieceCount; i++)
	{
		float f = (float)i / (m_wormPieceCount - 1);
		if (i == 0)
			m_wormPieces[i].mesh.load("centipede_head.fbx");
		else if (i == m_wormPieceCount - 1)
			m_wormPieces[i].mesh.load("centipede_tail.fbx");
		else
			m_wormPieces[i].mesh.load("centipede_body.fbx");
		m_wormPieces[i].mesh.setScale(m_wormScale);

		for (size_t iLeg = 0; iLeg < 2; iLeg++)
		{
			m_wormPieces[i].legs[iLeg].leg.load("centipede_leg.fbx");
			m_wormPieces[i].legs[iLeg].leg.setScale(m_wormScale);
			m_wormPieces[i].legs[iLeg].claw.load("centipede_claw.fbx");
			m_wormPieces[i].legs[iLeg].claw.setScale(m_wormScale);
		}
		m_wormPieces[i].legs[0].legOffset = float3(0.68f, -0.2f, 0);
		m_wormPieces[i].legs[0].desiredDirection = float3(1, 0, 0);
		m_wormPieces[i].legs[0].desiredDirection.Normalize();
		m_wormPieces[i].legs[1].legOffset = float3(-0.68f, -0.2f, 0);
		m_wormPieces[i].legs[1].desiredDirection = float3(-1, 0, 0);
		m_wormPieces[i].legs[1].desiredDirection.Normalize();
	}
}

void SmallWorm::accelerateTowardsTarget(float3 target, float3 destination, double dt)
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

void SmallWorm::onMessage(int type, sf::Packet& message)
{
	if (type == 0) {
		// init placement
		float3 position, normal;
		message >> position;
		message >> normal;
		initPlacement(position, normal);
	}
}

float4x4 SmallWorm::interpolateRotationMatrices(float4x4 mat1, float4x4 mat2, float factor)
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

DirectX::BoundingBox SmallWorm::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void SmallWorm::update(double dt)
{
	//m_timer += (float)dt;
	//m_growTimer = Clamp<float>(m_growTimer + (float)dt, 0, m_growTime);

	//move(getForward() * (float)dt * m_speed);

	//float distance = 0.2f;
	//float3 rayDir = float3::Transform(float3(0, 1, 0), getRotationMatrix());
	//float3 rayPos = getPosition() - rayDir * distance / 2;
	//float3 intersectionPos, intersectionNormal;
	//if (getScene()->m_mc->shortRaycast(rayPos, rayDir, distance, intersectionPos, intersectionNormal)) {
	//	float3 previousLeft = float3::Transform(float3(1, 0, 0), getRotationMatrix());
	//	float3 forward = previousLeft.Cross(intersectionNormal);
	//	forward.Normalize();
	//	float3 left = intersectionNormal.Cross(forward);
	//	left.Normalize();
	//	float4x4 rotMat = float4x4(left, intersectionNormal, forward);
	//	setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotMat));
	//	setPosition(intersectionPos);

	//	// Animate movement
	//	rotateByAxis(intersectionNormal, sin(m_timer) * (DirectX::XM_PI / 4) * (float)dt);
	//}

	if (m_isTraversing) {
		if (m_pathfinding.isLoaded())
		{
			if (m_pathfinding->points.size() > 0) {
				if (m_activePointIndex == -1) {
					m_activePointIndex = m_pathfinding->points.size() - 1;
				}
				else {
					float3 target = m_pathfinding->points[m_activePointIndex];
					// Move towards target
					accelerateTowardsTarget(target, m_pathfinding->points[0], dt);
					move(m_velocity * (float)dt);
					lookTo(m_velocity);
					// check distance to pathfinding point
					if ((target - getPosition()).Length() < m_checkpointDistance)
					{
						// destroy terrain
						if (getScene()->m_mc->isInGround(target))
						{
							getScene()->m_mc->destroySphere(getPosition(), m_destructionRadius);
							// sync destruction
							NetShared::Explosion exp;
							exp.position = getPosition();
							exp.radius = m_destructionRadius;
							Client::getInstance()->addExplosion(exp);
						}
						// handle path index
						if (m_activePointIndex == 0) {
							m_isTraversing = false; // destination reached
							m_activePointIndex = -1;
						}
						else
							m_activePointIndex--; // next point in pathfinding
					}
				}
			}
			else
				m_isTraversing = false; // no path
		}
	}
	else {
		// Go to random position
		m_desiredVelocity = 0.7f;
		float3 rDir = RandomFloat3(-1, 1);
		rDir.Normalize();
		rDir *= RandomFloat(2, 5);
		float3 rPosition = getPosition() + rDir;
		if (getScene()->m_mc->isOnEdge(rPosition)) {
			m_pathfinding.clear();
			m_pathfinding.load(getPosition(), rPosition, getScene()->m_mc.get(), 1); // start thread to execute path
			m_isTraversing = true;
		}
	}

	updateWormParts(dt);

	if (m_growTimer >= m_growTime)
	{
		if (isHost())
			getScene()->createNetworkGameObject(NetworkObjectIdentifier::NetworkClass::NOT_Worm, getPosition());
		markForDeletion();
	}
}

void SmallWorm::initPlacement(float3 position, float3 normal)
{
	setPosition(position);
	float3 forward = normal.Cross(float3::Up);
	forward.Normalize();
	float3 left = normal.Cross(forward);
	left.Normalize();
	float4x4 rotMat = float4x4(left, normal, forward);
	setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotMat));
	rotateByAxis(normal, RandomFloat(0, DirectX::XM_2PI));
}

SmallWorm::SmallWorm() : GameObject(Identifier::GetClassID<SmallWorm>(), PhysicsType::Static)
{
	setupWormPieces();
}
