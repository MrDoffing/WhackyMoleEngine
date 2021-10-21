#pragma once
#include "SceneItem.h"
#include "PipelineState.h"
#include "Particle.h"
#include "Emitter.h"
#include "MeshRepository.h"
#include "fstreamLib.h"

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
				"Radius Range", &m_radiusRange.x, &m_radiusRange.y, 0.1f, 0, 10, "%.1f", "%.1f");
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
	float2 scaleRange = float2(0.2f, 0.5f);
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
	void updateMesh();
	void killParticle(size_t idx);
	void refreshParticle(size_t idx, const ParticleProperties& particle, const Transformation& transform);
	void updateParticles(double dt);

	void fillBuffer();

public:
	std::string getIdentifier() const;
	void setIdentifier(std::string identifier);
	size_t getActiveParticles() const;
	size_t getParticleCapacity() const;

	std::vector<Emitter>& getEmitters();

	void emit(const ParticleProperties& particle, const Transformation& transform, size_t count = 1);

	void update(double dt);
	void draw();

	void imgui_properties();

	void clear();
	void read(std::ifstream& file);
	void write(std::ofstream& file);

	ParticleCache();
};