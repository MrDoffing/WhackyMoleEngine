#include "pch.h"
#include "Emitter.h"
#include "ParticleCache.h"
#include "fstreamLib.h"

void Emitter::onMovement(const ParticleProperties& particle, const Transformation& transform, double dt)
{
	if (m_cache != nullptr && m_emitType == Emit_Trail)
	{
		if (m_firstIteration)
			m_firstIteration = false; // next iteration will not be skipped
		else
		{
			int emits = 0;
			switch (m_trailType)
			{
			case Emitter::Trail_Constant:
				if (m_emitsPerSecond == 0)
					break; // skip
				m_timeAccumulation += (float)dt;
				emits = (int)floor(m_timeAccumulation * m_emitsPerSecond);
				m_timeAccumulation -= (float)emits / m_emitsPerSecond;
				break;
			case Emitter::Trail_Distance:
				if (m_emitsPerUnit == 0)
					break; // skip
				m_distanceAccumulation += (particle.position - m_previousParticle.position).Length();
				emits = (int)floor(m_distanceAccumulation * m_emitsPerUnit);
				m_distanceAccumulation -= (float)emits / m_emitsPerUnit;
				break;
			}
			ParticleProperties interpolatedParticle;
			Transformation interpolatedTransform;
			for (size_t i = 0; i < emits; i++)
			{
				float f = (float)i / emits;
				interpolatedParticle.position = Lerp<float3>(m_previousParticle.position, particle.position, f);
				interpolatedParticle.velocity = Lerp<float3>(m_previousParticle.velocity, particle.velocity, f);
				interpolatedParticle.color = Lerp<float3>(m_previousParticle.color, particle.color, f);
				interpolatedTransform.setPosition(Lerp<float3>(m_previousTransform.getPosition(), transform.getPosition(), f));
				interpolatedTransform.setRotation(Lerp<DirectX::SimpleMath::Quaternion>(m_previousTransform.getRotation(), transform.getRotation(), f));
				interpolatedTransform.setScale(Lerp<float3>(m_previousTransform.getScale(), transform.getScale(), f));
				m_cache->emit(interpolatedParticle, interpolatedTransform);
			}
		}
	}
	m_previousParticle = particle;
	m_previousTransform = transform;
}

void Emitter::onDeath(const ParticleProperties& particle, const Transformation& transform)
{
	if (m_cache != nullptr && m_emitType == Emit_Death)
		m_cache->emit(particle, transform, m_deathBurstCount);
}

void Emitter::onCollision(const ParticleProperties& particle, const Transformation& transform)
{
	if (m_cache != nullptr && m_emitType == Emit_Collision)
		m_cache->emit(particle, transform, m_collisionBurstCount);
}

void Emitter::setEmitsPerSecond(float value)
{
	m_emitsPerSecond = value;
	m_timeAccumulation = RandomFloat(0, 1) * (1.f / m_emitsPerSecond);
}

void Emitter::setEmitsPerUnit(float value)
{
	m_emitsPerUnit = value;
}

void Emitter::setDeathBurstCount(int value)
{
	m_deathBurstCount = value;
}

void Emitter::setCollisionBurstCount(int value)
{
	m_collisionBurstCount = value;
}

void Emitter::imgui_properties()
{
	if (m_cache == nullptr)
		ImGui::Text("Cache: NULL");
	else
		ImGui::Text("Cache: %s", m_cache->getIdentifier().c_str());
	static std::string EmitTypeStr[EmitType::NrOfTypes] = { "Trail", "Death", "Collision" };
	ImGui::SetNextItemWidth(100);
	if (ImGui::BeginCombo("EmitType", EmitTypeStr[m_emitType].c_str()))
	{
		for (size_t i = 0; i < EmitType::NrOfTypes; i++)
		{
			bool selected = (m_emitType == i);
			if (ImGui::Selectable(EmitTypeStr[i].c_str(), selected))
				m_emitType = (EmitType)i;
		}
		ImGui::EndCombo();
	}
	ImGui::PushItemWidth(75);
	switch (m_emitType)
	{
	case Emitter::Emit_Trail: {
		ImGui::SetNextItemWidth(100);
		static std::string TrailEmitTypeStr[TrailEmitType::NrOfTrailTypes] = { "Constant", "Distance" };
		if (ImGui::BeginCombo("TrailType", TrailEmitTypeStr[m_trailType].c_str()))
		{
			for (size_t i = 0; i < TrailEmitType::NrOfTrailTypes; i++)
			{
				bool selected = (m_trailType == i);
				if (ImGui::Selectable(TrailEmitTypeStr[i].c_str(), selected))
					m_trailType = (TrailEmitType)i;
			}
			ImGui::EndCombo();
		}
		switch (m_trailType)
		{
		case Emitter::Trail_Constant:
			ImGui::SliderFloat("Emits/Seconds", &m_emitsPerSecond, 0, 100);
			break;
		case Emitter::Trail_Distance:
			ImGui::SliderFloat("Emits/Unit", &m_emitsPerUnit, 0, 100);
			break;
		}
		break;
	}
	case Emitter::Emit_Death:
		if (ImGui::InputInt("Burst Count", &m_deathBurstCount))
			m_deathBurstCount = max(0, m_deathBurstCount);
		break;
	case Emitter::Emit_Collision:
		if (ImGui::InputInt("Burst Count", &m_collisionBurstCount))
			m_collisionBurstCount = max(0, m_collisionBurstCount);
		break;
	}
	ImGui::PopItemWidth();
}

void Emitter::clear()
{
	m_trailType = TrailEmitType::Trail_Constant;
	m_emitType = Emit_Trail;
	m_emitsPerSecond = 0;
	m_emitsPerUnit = 0;
	m_deathBurstCount = 0;
	m_collisionBurstCount = 0;
	m_timeAccumulation = 0;
	m_distanceAccumulation = 0;
	m_cache = nullptr;
	m_tempCacheID = "";
	m_firstIteration = true;
	m_previousParticle = ParticleProperties();
}

void Emitter::read(std::ifstream& file)
{
	clear();

	fileRead(file, m_trailType);
	fileRead(file, m_emitType);
	fileRead(file, m_emitsPerSecond);
	fileRead(file, m_emitsPerUnit);
	fileRead(file, m_deathBurstCount);
	fileRead(file, m_collisionBurstCount);
	fileRead(file, m_tempCacheID);

	// randomize time offset
	if (m_emitType == Emit_Trail)
	{
		if (m_trailType == Trail_Constant)
			m_timeAccumulation = RandomFloat(0, 1) * (1.f / m_emitsPerSecond);
		else if (m_trailType == Trail_Distance)
			m_distanceAccumulation = RandomFloat(0, 1) * (1.f / m_emitsPerUnit);
	}
}

void Emitter::write(std::ofstream& file)
{
	fileWrite(file, m_trailType);
	fileWrite(file, m_emitType);
	fileWrite(file, m_emitsPerSecond);
	fileWrite(file, m_emitsPerUnit);
	fileWrite(file, m_deathBurstCount);
	fileWrite(file, m_collisionBurstCount);
	std::string strID = m_cache->getIdentifier();
	fileWrite(file, strID);
}

void Emitter::link(const std::vector<std::shared_ptr<ParticleCache>>& caches)
{
	for (size_t i = 0; i < caches.size(); i++)
	{
		if (caches[i]->getIdentifier() == m_tempCacheID)
		{
			m_cache = caches[i].get();
			break;
		}
	}
}

Emitter::Emitter(ParticleCache* cache)
{
	m_cache = cache;
}