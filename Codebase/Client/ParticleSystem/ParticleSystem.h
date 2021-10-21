#pragma once
#include "SimpleDirectX.h"
#include "MeshRepository.h"
#include "PipelineState.h"
#include "GameObject.h"

class ParticleCache;
class Emitter;

struct ParticleProperties {
	float3 position;
	float3 rotation;
	float3 rotationAxis;
	float scale, startScale;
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
	ParticleProperties previousParticle;
public:
	void onMovement(const ParticleProperties& particle, double dt);
	void onDeath(const ParticleProperties& particle);
	void onCollision(const ParticleProperties& particle);

	void imgui_properties();

	void read(std::ifstream& file);
	void write(std::ofstream& file);

	Emitter(ParticleCache* cache = nullptr);
};

struct ParticleDescription {
	class SpawnShape {
	private:
		float3 m_offset;
		virtual float3 _getSpawn() const { return float3(0, 0, 0); }
		virtual void _imgui_properties() {}
		virtual void _read(std::ifstream& file) {}
		virtual void _write(std::ofstream& file) {}

	public:
		virtual std::string getName() const { return "Point"; }
		void read(std::ifstream& file) {
			fileRead(file, m_offset);
			_read(file);
		}
		void write(std::ofstream& file) {
			fileWrite(file, m_offset);
			_write(file);
		}
		float3 getSpawn() const { return _getSpawn() + m_offset; }
		void imgui_properties() {
			ImGui::InputFloat3("Offset", (float*)&m_offset);
			_imgui_properties();
		}
	};
	class SphereShape : public SpawnShape {
		float2 m_radiusRange = float2(0, 1);
		std::string getName() const override { return "Sphere"; }
		float3 _getSpawn() const {
			float radius = RandomFloat(m_radiusRange.x, m_radiusRange.y);
			float3 spawn = float3(RandomFloat(-1.f, 1.f), RandomFloat(-1.f, 1.f), RandomFloat(-1.f, 1.f));
			spawn.Normalize();
			spawn *= radius;
			return spawn;
		}
		void _imgui_properties() {
			ImGui::DragFloatRange2(
				"Radius Range", &m_radiusRange.x, &m_radiusRange.y, 0.1, 0, 10, "%.1f", "%.1f");
		}
		void _read(std::ifstream& file) { fileRead(file, m_radiusRange); }
		void _write(std::ofstream& file) { fileWrite(file, m_radiusRange); }
	};
	class BoxShape : public SpawnShape {
		float3 m_pointStart = float3(-1.f), m_pointEnd = float3(1.f);
		std::string getName() const override { return "Box"; }
		float3 _getSpawn() const {
			return float3(RandomFloat(m_pointStart.x, m_pointEnd.x),
				RandomFloat(m_pointStart.y, m_pointEnd.y),
				RandomFloat(m_pointStart.z, m_pointEnd.z));
		}
		void _imgui_properties() {
			ImGui::InputFloat3("Start Point", (float*)&m_pointStart);
			ImGui::InputFloat3("End Point", (float*)&m_pointEnd);
		}
		void _read(std::ifstream& file) {
			fileRead(file, m_pointStart);
			fileRead(file, m_pointEnd);
		}
		void _write(std::ofstream& file) {
			fileWrite(file, m_pointStart);
			fileWrite(file, m_pointEnd);
		}
	};
	enum SpawnType {
		SpawnType_Point,
		SpawnType_Sphere,
		SpawnType_Box
	} spawnType = SpawnType_Point;
	SpawnShape pointShape;
	SphereShape sphereShape;
	BoxShape boxShape;

	std::vector<float3> colors = { float3(1, 1, 1) };
	bool lookToVelocity = false;
	bool randomRotation = true;
	float3 fixedRotation = float3(0, 0, 0);
	float2 scaleRange = float2(0.2, 0.5f);
	float2 lifetimeRange = float2(1, 2);
	bool inheritVelocity = true;
	float3 velocityDirection = float3(0, 0, 1);
	float2 velocityAngleRange = float2(0, DirectX::XM_PI);
	float2 velocityIntensityRange = float2(0.2f, 0.5f);
	float3 gravity = float3(0, -1, 0);
	float slowdown = 0.f;
	std::string meshName = "cube.fbx";

	bool collideWithTerrain = false;
	bool destroyOnCollision = false;
	float collisionBounce = 1.f;

	bool mapSizeToLifetime = false;
	float mapSize_middleFactor = 0;
	bool mapColorToLifetime = false;

	SpawnShape* getShape();
	SpawnShape* getShape(SpawnType type);
	void imgui_properties();

	void read(std::ifstream& file);
	void write(std::ofstream& file);
};

class ParticleCache : public SceneItem {
public:
	struct ModelInstanceBuffer {
		float4x4 worldMatrix;
		float4x4 invTraWorldMatrix;
		float3 color;
	};
private:
	std::string m_identifier = "NoName";

	std::shared_ptr<PipelineInstancingInstance> m_pipelineInstance = std::make_shared<PipelineInstancingInstance>(PipelineStateIdentifier::State_ModelInstancing);
	std::vector<Particle> m_particles;
	VertexBuffer<ModelInstanceBuffer> m_vbuffer_particles;
	size_t m_activeParticles = 0;

	std::vector<Emitter> m_emitters;

	std::shared_ptr<Mesh> m_mesh;
	ParticleDescription m_description;

private:
	void killParticle(size_t idx);
	void refreshParticle(size_t idx, const ParticleProperties& particle);
	void updateParticles(double dt);

	void fillBuffer();

public:
	std::string getIdentifier() const;
	void setIdentifier(std::string identifier);
	size_t getActiveParticles() const;
	size_t getParticleCapacity() const;

	std::vector<Emitter>& getEmitters();

	void emit(const ParticleProperties& particle, size_t count = 1);

	void update(double dt);
	void draw();

	void imgui_properties();

	void read(std::ifstream& file);
	void write(std::ofstream& file);

};

class ParticleSystem : public GameObject
{
private:
	std::vector<Emitter> m_emitters;

	int m_selectedCache = -1;
	std::vector<std::shared_ptr<ParticleCache>> m_caches;
	int m_cacheIDCounter = 0;

	void _draw(const float4x4& matrix) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	void imgui_properties();

	void loadPreset(std::string presetName);
	void storePreset(std::string presetName);

	ParticleSystem();

};

