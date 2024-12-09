#include "pch.h"
#include "MineralDepositEffect.h"
#include "Scene.h"

float3 MineralDepositEffect::calcThrow(float3 source, float3 target, float gravity, float extraHeight, float& time)
{
	float p_start = source.y; // start height
	float p_end = target.y;
	float g = gravity;	   // gravity
	float H = p_end - p_start; // jump difference
	float errorJump = extraHeight;
	H = max(H, 0) + errorJump;	// jump height (always positive)
	float v = sqrt(-2 * H * g); // vertical velocity

	float sqrtPart = (float)pow(v / g, 2) - 2 * (p_start - p_end) / g;
	if (sqrtPart < 0)
		return float3(0, 0, 0); // impossible jump (do nothing)
	float t0 = -v / g + sqrt(sqrtPart);
	float t1 = -v / g - sqrt(sqrtPart);
	float t = max(t0, t1);
	time = t; // return time

	float3 horizontalMovement = (target - source) * float3(1, 0, 1);
	float3 horizontalVelocity = horizontalMovement / t;
	return float3(horizontalVelocity.x, v, horizontalVelocity.z);
}

bool MineralDepositEffect::isDepositing() const
{
	return m_depositing;
}

float3 MineralDepositEffect::getTarget() const
{
	return m_target;
}

float MineralDepositEffect::getArcHeight() const
{
	return m_arcHeight;
}

void MineralDepositEffect::setIfDepositing(bool state)
{
	m_depositing = state;
}

void MineralDepositEffect::setEmitRate(float rate)
{
	if (m_ps.get())
	{
		for (int i = 0; i < m_ps->getEmitterCount(); i++)
		{
			m_ps->getEmitter(i).setEmitsPerSecond(rate);
		}
	}
}

void MineralDepositEffect::setTarget(float3 target)
{
	m_target = target;
}

void MineralDepositEffect::setArcHeight(float height)
{
	m_arcHeight = height;
}

void MineralDepositEffect::init()
{
	if (!isLinked())
		return;
	m_ps = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_ps->loadPreset("depositMinerals");
	m_ps->setEmitingState(false);
}

void MineralDepositEffect::update(double dt)
{
	if (m_ps.get())
	{
		// simulate deposit rate
		switch (m_depositState) // handle state switching
		{
		case MineralDepositEffect::Inactive:
			m_depositState = (m_depositing ? StartDeposit : Inactive);
			break;
		case MineralDepositEffect::StartDeposit:
			m_depositState = (m_depositing ? Depositing : EndDeposit);
			break;
		case MineralDepositEffect::Depositing:
			m_depositState = (m_depositing ? Depositing : EndDeposit);
			break;
		case MineralDepositEffect::EndDeposit:
			m_depositState = (m_depositing ? StartDeposit : Inactive);
			break;
		}

		if (m_depositState == StartDeposit) // on begin
		{
			m_ps->setEmitingState(true); // start particle system
		}
		if (m_depositState == EndDeposit) // on end
		{
			// Reset
			m_depositTimer = 0.0;
			m_depositNumber = 0;
			m_ps->setEmitingState(false); // stop particle system
		}

		if (m_depositing)
		{
			m_depositTimer += (float)dt;
			m_depositRate = max(m_maxDepositRate, m_minDepositRate * (float)pow(0.9f, m_depositNumber));

			if (m_depositing && m_depositTimer > m_depositRate)
			{
				m_depositTimer = 0.0;
				m_depositNumber++;
			}

			float emitRate = Map(m_depositRate, m_minDepositRate, m_maxDepositRate, 1, 10);
			setEmitRate(emitRate);
		}

		// update system
		m_ps->setPosition(getPosition());

		// update caches
		float3 source = m_ps->getPosition();
		float3 target = m_target;
		for (int i = 0; i < m_ps->getCacheCount(); i++) // iterate caches
		{
			std::shared_ptr<ParticleCache> cache = m_ps->getCache(i);
			if (cache.get())
			{
				ParticleDescription& desc = cache->getDescription();
				float time = 0;
				float3 velocity = calcThrow(source, target, desc.gravity.y, m_arcHeight, time);
				desc.velocityDirection = velocity;
				desc.velocityDirection.Normalize();
				desc.velocityIntensityRange = float2(1.f) * velocity.Length();
				desc.lifetimeRange = float2(1.f) * time; // die when reaching target position
				desc.colors = m_mineralColors;
			}
		}
	}
}

MineralDepositEffect::MineralDepositEffect()
{
}

MineralDepositEffect::~MineralDepositEffect()
{
	if (isLinked() && m_ps.get())
		m_ps->markForDeletion();
}
