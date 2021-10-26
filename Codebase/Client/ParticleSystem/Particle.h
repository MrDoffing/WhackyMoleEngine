#pragma once
#include "PointLight.h"

class Emitter;

/* Current state of a particle */
struct ParticleProperties {
	float3 position;
	float3 rotation;
	float3 rotationAxis;
	float scale = 0, startScale = 0;
	float3 velocity;
	float lifetime = 0;
	float timeleft = 0;
	float3 color;
};

/* Contains particle properties, emitters and light info to support particle system behavior */
struct Particle {
	ParticleProperties m_properties; // particle state

	std::shared_ptr<DrawablePointLight> m_light; // light info

	std::vector<Emitter> m_emitters; // list of emitters to generate new particles

	bool isAlive() const {
		return m_properties.timeleft != 0;
	}
};

