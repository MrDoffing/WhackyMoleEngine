#include "pch.h"
#include "FlyingPickaxe.h"
#include "scene.h"

void FlyingPickaxe::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
	m_mesh.renderOutline(true);
	m_mesh.getOutline()->setColor(float3(1, 1, 1));
	m_mesh.getOutline()->setThickness(0.005);
	m_mesh.getOutline()->hideBehindDepth(true);

	for (int i = 0; i < (int)m_linesParticles.size() - 1; i++)
	{
		Graphics::getInstance()->debugDraw_line(m_linesParticles[i].position, m_linesParticles[i + 1].position, float3(1, 1, 1));
	}
	if (m_linesParticles.size() > 0) {
		Graphics::getInstance()->debugDraw_line(m_linesParticles.back().position, getPickHeadPos(), float3(1, 1, 1));
	}
}

void FlyingPickaxe::_update(double dt)
{
	m_mesh.rotateByAxis(float3(1, 0, 0), (float)dt * m_spinSpeed);
	lookTo(m_direction);
	rotateByAxis(getForward(), m_rotZ);

	float distToSource = (m_source->getPosition() - getPosition()).Length();

	float speed = (m_isReturning ? m_speedReturn : m_speedThrow);
	float movDistance = (float)dt * speed;
	float3 movement = m_direction * movDistance;
	if (!m_isReturning) {
		float3 intersectionPos, intersectionDir;
		float rayDist = movDistance + 0.01f;
		if (getScene()->m_mc->raycast(getPosition(), m_direction, rayDist, intersectionPos, intersectionDir)) {
			getScene()->m_mc->damageSphere(intersectionPos, 0.5f, 0.5f);

			m_isReturning = true;

			Transformation tt;
			tt.lookTo(-m_direction);
			float3 forward = tt.getForward();
			float3 right = tt.getRight();
			tt.rotateByAxis(right, DegreeToRadian(35.f));
			tt.rotateByAxis(forward, RandomFloat(0, 1) * DirectX::XM_2PI);
			m_returnDirection = tt.getForward();

			m_returnDist = distToSource;

			m_rotZ = RandomFloat(0, 1) * DirectX::XM_2PI;
		}
	}
	else {
		float3 desiredDir = Normalize(m_source->getPosition() - getPosition());
		float f = Clamp<float>(1.f - distToSource / m_returnDist, 0, 1);
		float f2 = pow(f, 1.f / 4.f);
		m_direction = Normalize(Lerp<float3>(m_returnDirection, desiredDir, f2));
		if (distToSource < 0.1f) {
			markForDeletion();
		}
	}
	if (distToSource > 10.f) {
		markForDeletion();
	}

	move(movement);

	// line particles
	m_spawnTimer += (float)dt;
	if (m_spawnTimer > 1.f / m_lineSpawnRate) {
		m_spawnTimer = fmod(m_spawnTimer, 1.f / m_lineSpawnRate);
		//m_spawnTimer -= 1.f / m_lineSpawnRate;
		float3 pos = getPickHeadPos();
		m_linesParticles.push_back({ pos, m_lineLifetime });
	}
	for (int i = (int)m_linesParticles.size() - 1; i >= 0; i--)
	{
		m_linesParticles[i].lifetime -= (float)dt;
		if (m_linesParticles[i].lifetime <= 0.f) {
			m_linesParticles.erase(m_linesParticles.begin() + i);
		}
	}
}

DirectX::BoundingBox FlyingPickaxe::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void FlyingPickaxe::init(float3 pos, float3 dir, GameObject* source, ClientID ownerId)
{
	dir.Normalize();
	setPosition(pos);
	m_direction = dir;
	m_source = source;
	m_clientId = ownerId;
}

FlyingPickaxe::FlyingPickaxe() : GameObject(Identifier::GetClassID<FlyingPickaxe>(), PhysicsType::Dynamic)
{
	m_mesh.load("Pickaxe.fbx");
	m_mesh.setScale(float3::One);

	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	attachSphere(
		float3(),															// pos
		Quaternion::CreateFromAxisAngle(float3(0, 1, 0), DirectX::XM_PIDIV2),// rot
		0.1f,																// radius 
		material,															// material
		true,																// query shape
		false,																// simulation
		true,																// is trigger shape
		filterData,															// filter data
		queryFilterData);													// query filter data
	setMass(100.f);
}

void FlyingPickaxe::onCollision(GameObject* object)
{
	if (!m_isReturning) {
		m_isReturning = true;

		Transformation tt;
		tt.lookTo(-m_direction);
		float3 forward = tt.getForward();
		float3 right = tt.getRight();
		tt.rotateByAxis(right, DegreeToRadian(35.f));
		tt.rotateByAxis(forward, RandomFloat(0, 1) * DirectX::XM_2PI);
		m_returnDirection = tt.getForward();

		float distToSource = (m_source->getPosition() - getPosition()).Length();
		m_returnDist = distToSource;

		m_rotZ = RandomFloat(0, 1) * DirectX::XM_2PI;

		if (object == nullptr)
			return;
		IPlayer* playerInterface = object->getComponent<IPlayer>();
		if (object->getClassID() == Identifier::GetClassID<Mineral>()) {
			Mineral* mineralObj = static_cast<Mineral*>(object);
			mineralObj->takeDamage(10, true);
		}
		else if (playerInterface != nullptr) {
			float3 knockback = Normalize(object->getPosition() - getPosition()) * 2.f;
			playerInterface->dealDamage(30, m_clientId, NetShared::DamageType::Pickaxe, knockback);
		}
	}
}
