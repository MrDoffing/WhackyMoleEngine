#pragma once
#include "SceneItem.h"
#include "PipelineState.h"
#include "Particle.h"
#include "Emitter.h"
#include "MeshRepository.h"
#include "fstreamLib.h"

/* Description for particle behavior */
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
		void read(std::ifstream& file)
		{
			fileRead(file, m_offset);
			_read(file);
		}
		void write(std::ofstream& file)
		{
			fileWrite(file, m_offset);
			_write(file);
		}
		float3 getSpawn() const { return _getSpawn() + m_offset; }
		void imgui_properties()
		{
			ImGui::InputFloat3("Offset", (float*)&m_offset);
			_imgui_properties();
		}
	};
	class SphereShape : public SpawnShape {
		float2 m_radiusRange = float2(0, 1);
		std::string getName() const override { return "Sphere"; }
		float3 _getSpawn() const
		{
			float radius = RandomFloat(m_radiusRange.x, m_radiusRange.y);
			float3 spawn = float3(RandomFloat(-1.f, 1.f), RandomFloat(-1.f, 1.f), RandomFloat(-1.f, 1.f));
			spawn.Normalize();
			spawn *= radius;
			return spawn;
		}
		void _imgui_properties()
		{
			ImGui::DragFloatRange2(
				"Radius Range", &m_radiusRange.x, &m_radiusRange.y, 0.1f, 0, 10, "%.1f", "%.1f");
		}
		void _read(std::ifstream& file) { fileRead(file, m_radiusRange); }
		void _write(std::ofstream& file) { fileWrite(file, m_radiusRange); }
	};
	class BoxShape : public SpawnShape {
		float3 m_pointStart = float3(-1.f), m_pointEnd = float3(1.f);
		std::string getName() const override { return "Box"; }
		float3 _getSpawn() const
		{
			return float3(RandomFloat(m_pointStart.x, m_pointEnd.x),
				RandomFloat(m_pointStart.y, m_pointEnd.y),
				RandomFloat(m_pointStart.z, m_pointEnd.z));
		}
		void _imgui_properties()
		{
			ImGui::InputFloat3("Start Point", (float*)&m_pointStart);
			ImGui::InputFloat3("End Point", (float*)&m_pointEnd);
		}
		void _read(std::ifstream& file)
		{
			fileRead(file, m_pointStart);
			fileRead(file, m_pointEnd);
		}
		void _write(std::ofstream& file)
		{
			fileWrite(file, m_pointStart);
			fileWrite(file, m_pointEnd);
		}
	};
	class MeshShape : public SpawnShape {
	private:
		std::string m_tempName = "";
		std::string m_loadedMeshName = "";
		std::shared_ptr<Mesh> m_mesh;
	public:
		void load(std::string mesh) 
		{
			if (mesh != "") 
			{
				std::shared_ptr<MeshResource> resource = MeshRepository::getInstance()->get(mesh);
				if (resource.get()) 
				{
					m_loadedMeshName = m_tempName;
					m_mesh = resource->mesh;
				}
			}
		}
	private:
		std::string getName() const override { return "Mesh"; }
		float3 _getSpawn() const
		{
			float3 position, normal;
			if (m_mesh.get())
				if (!m_mesh->getRandomPointOnMesh(position, normal))
					position = float3(0.f); // if failed to fetch position
			return position;
		}
		void _imgui_properties()
		{
			ImGui::Text("Mesh Loaded: %s", m_loadedMeshName.c_str());
			if (ImGui::InputText("Mesh Name", &m_tempName, ImGuiInputTextFlags_EnterReturnsTrue))
				load(m_tempName);
		}
		void _read(std::ifstream& file)
		{
			fileRead(file, m_tempName);
			load(m_tempName);
		}
		void _write(std::ofstream& file)
		{
			fileWrite(file, m_loadedMeshName);
		}
	};
	enum SpawnType {
		SpawnType_Point,
		SpawnType_Sphere,
		SpawnType_Box,
		SpawnType_Mesh
	} spawnType = SpawnType_Point;
	SpawnShape pointShape;
	SphereShape sphereShape;
	BoxShape boxShape;
	MeshShape meshShape;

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

	bool useOrbiting = false;
	float3 orbitOrigin;
	float orbitAcceleration = 1;
	float despawnOrbitDistance = 0;

	bool useLights = false;
	float lightScale = 5.f;

	SpawnShape* getShape();
	SpawnShape* getShape(SpawnType type);
	void imgui_properties();

	void read(std::ifstream& file);
	void write(std::ofstream& file);
};

/* Particle container. Holds data for particles and updates them based on a particle description. Cannot emit particles, use emitters to emit. */
class ParticleCache : public SceneItem {
public:
	struct ParticleInstanceBuffer {
		float4x4 worldMatrix;
		float3 color;
	};
private:
	std::string m_identifier = "NoName"; // identifer (used to link emitters, important to be unique)

	std::shared_ptr<PipelineInstancingInstance> m_pipelineInstance = std::make_shared<PipelineInstancingInstance>(PipelineStateIdentifier::State_Particles);
	std::vector<Particle> m_particles; // particle data
	VertexBuffer<ParticleInstanceBuffer> m_vbuffer_particles; // rendering buffer (instancing)
	size_t m_activeParticles = 0; // number of alive particles

	std::vector<Emitter> m_emitters; // template emitter list (particles will get these emitters when created)

	std::shared_ptr<Mesh> m_mesh; // mesh used for the particles
	ParticleDescription m_description; // particle behavior description

	std::mutex m_mlock;

private:
	/* deactivate particle and update particles emitters (onDeath) */
	void killParticle(Particle& particle);
	/* activate particle with new data based on description */
	void refreshParticle(size_t idx, const ParticleProperties& particle, const Transformation& transform);
	void updateParticle(Particle* p, double dt);
	void updateParticles(double dt);

	/* fill vertex buffer with particle data */
	void fillBuffer();

public:
	std::string getIdentifier() const;
	void setIdentifier(std::string identifier);
	/* Returns number of particles that is alive (timeAlive > 0)*/
	size_t getActiveParticles() const;
	/* Returns particle list capacity (need to reallocate data if exceeded) */
	size_t getParticleCapacity() const;
	/* Get particle description reference (need to call reloadMeshFromDescription if meshName is changed) */
	ParticleDescription& getDescription();
	/* Updates mesh reference from description */
	void reloadMeshFromDescription();

	std::vector<Emitter>& getEmitters();
	/* Remove emitter and sync all particles emitters to be the same */
	void removeEmitter(size_t idx);

	/*
	Spawn particles based on particle and a transform.
	Spawned particles may inherit data from particle data.
	Spawned particles will be oriented based on the transform parameter.
	*/
	void emit(const ParticleProperties& particle, const Transformation& transform, size_t count = 1);

	void update(double dt);
	void draw();

	void imgui_properties();

	void clear();
	void read(std::ifstream& file);
	void write(std::ofstream& file);

	ParticleCache();
};