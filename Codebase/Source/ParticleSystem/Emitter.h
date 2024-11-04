#pragma once
#include "Particle.h"
#include "Transformation.h"

class ParticleCache;

/* Handles generating particles for a ParticleCache class */
class Emitter {
private:
	enum TrailEmitType {
		Trail_Constant,
		Trail_Distance,
		NrOfTrailTypes
	} m_trailType = TrailEmitType::Trail_Constant;
	enum EmitType {
		Emit_Trail,
		Emit_Death,
		Emit_Collision,
		NrOfTypes
	} m_emitType = Emit_Trail;
	float m_emitsPerSecond = 0;
	float m_emitsPerUnit = 0;
	int m_deathBurstCount = 0;
	int m_collisionBurstCount = 0;
	float m_timeAccumulation = 0;
	float m_distanceAccumulation = 0;
	ParticleCache* m_cache = nullptr;
	std::string m_tempCacheID;

	bool m_firstIteration = true;
	ParticleProperties m_previousParticle;
	Transformation m_previousTransform;

public:
	void onMovement(const ParticleProperties& particle, const Transformation& transform, double dt);
	void onDeath(const ParticleProperties& particle, const Transformation& transform);
	void onCollision(const ParticleProperties& particle, const Transformation& transform);

	void setEmitsPerSecond(float value);
	void setEmitsPerUnit(float value);
	void setDeathBurstCount(int value);
	void setCollisionBurstCount(int value);

	void imgui_properties();

	void clear();
	void read(std::ifstream& file);
	void write(std::ofstream& file);

	void link(const std::vector<std::shared_ptr<ParticleCache>>& caches);
	ParticleCache* getLink() const;

	Emitter(ParticleCache* cache = nullptr);
};