#pragma once

class Emitter;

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

struct Particle {
	ParticleProperties properties;

	std::vector<Emitter> emitters;

	bool isAlive() const {
		return properties.timeleft != 0;
	}
};

