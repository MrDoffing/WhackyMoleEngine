#include "pch.h"
#include "SmallWorm.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Worm.h"

void SmallWorm::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_wormPieces; i++)
	{
		m_meshPieces[i].draw();
	}

	//float height = 0.4f;
	//float r = 0.02;
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float4x4::CreateTranslation(float3(height / 2, 0, 0)) * float4x4::CreateScale(float3(height / 2, r, r)) * matrix, float3(1, 0, 0));
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float4x4::CreateTranslation(float3(0, height / 2, 0)) * float4x4::CreateScale(float3(r, height / 2, r)) * matrix, float3(0, 1, 0));
	//Graphics::getInstance()->debugDraw_model("cube.fbx", float4x4::CreateTranslation(float3(0, 0, height / 2)) * float4x4::CreateScale(float3(r, r, height / 2)) * matrix, float3(0, 0, 1));
	//Graphics::getInstance()->debugDraw_model("sphere.fbx", getPosition() + m_left * 0.25f, DirectX::SimpleMath::Quaternion(), float3(0.05f), float3(1, 0, 1));

}

void SmallWorm::updateWormParts(double dt)
{
	// interpolate position
	m_meshPieces[0].move((getPosition() - m_meshPieces[0].getPosition()) * (1 - pow(m_headSmoothFactor, (float)dt)));
	// interpolate rotation
	float4x4 desiredRotMatrix = getRotationMatrix();
	float3 desiredRight = float3::Transform(float3(1, 0, 0), desiredRotMatrix);
	float3 desiredUp = float3::Transform(float3(0, 1, 0), desiredRotMatrix);
	float3 desiredForward = float3::Transform(float3(0, 0, 1), desiredRotMatrix);
	float4x4 rotMatrix = m_meshPieces[0].getRotationMatrix();
	float3 currentRight = float3::Transform(float3(1, 0, 0), rotMatrix);
	float3 currentUp = float3::Transform(float3(0, 1, 0), rotMatrix);
	float3 currentForward = float3::Transform(float3(0, 0, 1), rotMatrix);
	currentRight += (desiredRight - currentRight) * (1 - pow(m_headSmoothFactor, (float)dt));
	currentUp += (desiredUp - currentUp) * (1 - pow(m_headSmoothFactor, (float)dt));
	currentForward += (desiredForward - currentForward) * (1 - pow(m_headSmoothFactor, (float)dt));
	currentRight.Normalize();
	currentUp.Normalize();
	currentForward.Normalize();
	m_meshPieces[0].setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(float4x4(currentRight, currentUp, currentForward)));
	// update body parts (position, rotation)
	for (size_t i = 1; i < m_wormPieces; i++)
	{
		float f = (float)i / (m_wormPieces - 1);
		float3 toNext = m_meshPieces[i - 1].getPosition() - m_meshPieces[i].getPosition();
		toNext.Normalize();
		m_meshPieces[i].setPosition(m_meshPieces[i - 1].getPosition() - toNext * m_meshPieces[i - 1].getScale().x);
		m_meshPieces[i].lookTo(toNext);
	}
	// update body scales
	for (size_t i = 0; i < m_wormPieces; i++)
	{
		float f = (float)i / ((float)m_wormPieces - 1);
		float growFactor = Map(m_growTimer / m_growTime, 0, 1, 1, m_growFactor);
		m_meshPieces[i].setScale(Lerp(m_wormScaleRange.x, m_wormScaleRange.y, f) * growFactor);
	}
}

void SmallWorm::setupWormPieces()
{
	for (size_t i = 0; i < m_wormPieces; i++)
	{
		m_meshPieces[i].load("sphere.fbx");
		m_meshPieces[i].setColor(float3(184 / 255.f, 66 / 255.f, 66 / 255.f));

		float f = (float)i / (m_wormPieces - 1);
		m_meshPieces[i].setScale(Lerp(m_wormScaleRange.x, m_wormScaleRange.y, f));
	}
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

DirectX::BoundingBox SmallWorm::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void SmallWorm::update(double dt)
{
	m_timer += (float)dt;
	m_growTimer = Clamp<float>(m_growTimer + (float)dt, 0, m_growTime);

	move(getForward() * (float)dt * m_speed);

	float distance = 0.2f;
	float3 rayDir = float3::Transform(float3(0, 1, 0), getRotationMatrix());
	float3 rayPos = getPosition() - rayDir * distance / 2;
	float3 intersectionPos, intersectionNormal;
	if (getScene()->m_mc->shortRaycast(rayPos, rayDir, distance, intersectionPos, intersectionNormal)) {
		float3 previousLeft = float3::Transform(float3(1, 0, 0), getRotationMatrix());
		float3 forward = previousLeft.Cross(intersectionNormal);
		forward.Normalize();
		float3 left = intersectionNormal.Cross(forward);
		left.Normalize();
		float4x4 rotMat = float4x4(left, intersectionNormal, forward);
		setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(rotMat));
		setPosition(intersectionPos);

		// Animate movement
		rotateByAxis(intersectionNormal, sin(m_timer) * (DirectX::XM_PI / 4) * (float)dt);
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
