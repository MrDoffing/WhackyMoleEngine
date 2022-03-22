#include "pch.h"
#include "Worm.h"
#include "Graphics.h"
#include "IOHandler.h"
#include "Scene.h"

void Worm::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_wormPieces; i++)
	{
		m_meshPieces[i].draw();
	}
	Graphics::getInstance()->debugDraw_model("sphere.fbx", m_destination, DirectX::SimpleMath::Quaternion(), float3(0.2f), float3(1, 0, 0));
	for (size_t i = 0; i < m_points.size(); i++)
	{
		Graphics::getInstance()->debugDraw_model("cube.fbx", m_points[i], DirectX::SimpleMath::Quaternion(), float3(0.2f), float3(1, 1, 0));
	}
}

void Worm::goToPoint(float3 position)
{
	m_destination = position;
	m_seekDestination = true;
	m_points = getScene()->m_mc->pathfind(getPosition(), position);
	m_activePointIndex = (int)m_points.size() - 1;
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

	// search minerals
	if (!m_seekDestination) {
		const std::vector<std::shared_ptr<MineralShard>>& shards = *getScene()->getGameObjects<MineralShard>();
		float3 target;
		float closestDistance = -1;
		for (size_t i = 0; i < shards.size(); i++)
		{
			if (shards[i]->isSleeping())
			{
				float distance = (shards[i]->getPosition() - getPosition()).Length();
				if (closestDistance == -1 || distance < closestDistance) {
					closestDistance = distance;
					target = shards[i]->getPosition();
				}
			}
		}
		if (closestDistance != -1)
			goToPoint(target);
	}

	// eat minerals
	{
		const std::vector<std::shared_ptr<MineralShard>>& shards = *getScene()->getGameObjects<MineralShard>();
		for (size_t i = 0; i < shards.size(); i++)
		{
			if ((shards[i]->getPosition() - getPosition()).Length() < 0.7f) {
				// eat shards
				shards[i]->markForDeletion();
			}
		}
	}

	// update movement along pathfinding
	if (m_seekDestination && m_activePointIndex != -1)
	{
		float3 target = m_points[m_activePointIndex];
		float velSpeed = m_velocity.Length();
		float3 velDir = m_velocity;
		velDir.Normalize();
		float3 desiredVelocity = target - getPosition();
		desiredVelocity.Normalize();
		desiredVelocity *= m_desiredVelocity;
		m_velocity += (desiredVelocity - m_velocity) * (1 - pow(m_acceleration, (float)dt));

		move(m_velocity * (float)dt);
		lookTo(m_velocity);

		// check distance to pathfinding point
		if ((target - getPosition()).Length() < m_checkpointDistance)
		{
			if (m_activePointIndex == 0)
				m_seekDestination = false; // stop pathfinding movement
			else
				m_activePointIndex--; // next point in pathfinding
		}

		getScene()->m_mc->destroySphere(getPosition(), 0.4f); // destroy terrain
	}

	// update worm parts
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

	// imgui properties
	if (ImGui::Begin("Worm Settings")) {
		ImGui::SliderFloat("Acceleration", &m_acceleration, 0, 1);
		ImGui::SliderFloat("Desired Velocity", &m_desiredVelocity, 0, 10);
	}
	ImGui::End();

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
