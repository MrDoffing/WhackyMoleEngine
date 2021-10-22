#include "pch.h"
#include "ParticleCache.h"
#include "Scene.h"
#include "Graphics.h"
#include "Profiler.h"
#include "ThreadPool.h"

void ParticleCache::updateMesh()
{
	if (m_description.meshName != "") {
		std::shared_ptr<MeshResource> resource = MeshRepository::getInstance()->get(m_description.meshName);
		m_mesh = nullptr;
		if (resource.get())
			m_mesh = resource->mesh;
	}
}

void ParticleCache::killParticle(size_t idx)
{
	Particle* p = &m_particles[idx];
	Transformation killTransform;
	killTransform.setPosition(p->properties.position);
	killTransform.setRotation(VectorToEulerAngles(p->properties.velocity));
	killTransform.setScale(p->properties.scale);
	// kill particle
	m_activeParticles--;
	p->properties.timeleft = 0;
	for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++)
		p->emitters[iEmitter].onDeath(p->properties, killTransform);
}

#include "IOHandler.h"
void ParticleCache::refreshParticle(size_t idx, const ParticleProperties& particle, const Transformation& transform)
{
	m_activeParticles++;
	Particle* p = &m_particles[idx];
	p->emitters = m_emitters;

	// set lifetime
	p->properties.lifetime = RandomFloat(m_description.lifetimeRange.x, m_description.lifetimeRange.y);
	p->properties.timeleft = p->properties.lifetime;

	// set color
	p->properties.color = (m_description.colors.size() == 0)
		? float3(1.f)
		: m_description.colors[rand() % m_description.colors.size()];

	// set scale
	p->properties.scale = RandomFloat(m_description.scaleRange.x, m_description.scaleRange.y);
	p->properties.startScale = p->properties.scale;

	// rotation
	if (m_description.randomRotation) {
		float3 rpoint = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		rpoint.Normalize();
		p->properties.rotation = VectorToEulerAngles(rpoint);
		p->properties.rotation.z = RandomFloat(0, DirectX::XM_2PI);
	}
	else
		p->properties.rotation = m_description.fixedRotation;

	// set position
	float4x4 rotMatrix = transform.getRotationMatrix();
	float3 worldSpawn = m_description.getShape()->getSpawn(); // local
	worldSpawn = float3::Transform(worldSpawn, transform.getScalingMatrix() * rotMatrix * transform.getTranslateMatrix());
	p->properties.position = worldSpawn;

	// set velocity
	p->properties.velocity = (m_description.inheritVelocity ? particle.velocity : float3(0.f)); // set start vel
	float yRot = RandomFloat(m_description.velocityAngleRange.x, m_description.velocityAngleRange.y);
	float zRot = RandomFloat(0, DirectX::XM_2PI);
	float3 baseDir = (m_description.velocityDirection.Length() == 0 ? float3(0, 0, 1) : m_description.velocityDirection);
	baseDir.Normalize();
	float3 forward = baseDir;
	float forwardDotUp = forward.Dot(float3(0, 1, 0));
	float3 up;
	if (abs(forwardDotUp) == 1)
		up = float3(1, 0, 0) * forwardDotUp;
	else {
		up = forward.Cross(float3(0, 1, 0)); // left or right
		up.Normalize();
		up = up.Cross(forward);
		up.Normalize();
	}
	float3 localDir = float3::Transform(baseDir, float4x4::CreateFromAxisAngle(up, yRot));
	localDir = float3::Transform(localDir, float4x4::CreateFromAxisAngle(forward, zRot));
	float3 dir = float3::Transform(localDir, rotMatrix);
	float velocityIntensity = RandomFloat(m_description.velocityIntensityRange.x, m_description.velocityIntensityRange.y);
	p->properties.velocity += dir * velocityIntensity; // apply start force
}

void ParticleCache::fillBuffer()
{
	if (m_vbuffer_particles.size() < m_activeParticles)
		m_vbuffer_particles.resize(m_activeParticles);
	// identify all active particles
	size_t step = 0;
	std::vector<int> indices;
	indices.resize(m_activeParticles);
	for (size_t i = 0; i < m_particles.size() && step < m_activeParticles; i++)
		if (m_particles[i].isAlive())
			indices[step++] = i;
	// Multi thread particle matrices
	int threads = ThreadPool::getInstance()->nrOfWorkerThreads();
	int perThread = indices.size() / threads; // thread work
	int rest = indices.size() % threads; // main thread work
	// threads
	for (size_t iThread = 0; iThread < threads; iThread++)
	{
		ThreadPool::getInstance()->queue([this, indices, perThread, iThread] {
			float4x4 matrix;
			int offset = iThread * perThread;
			for (size_t i = 0; i < perThread; i++)
			{
				Particle* p = &m_particles[indices[offset + i]];
				matrix = float4x4::CreateScale(p->properties.scale) * float4x4::CreateFromYawPitchRoll(p->properties.rotation.x, p->properties.rotation.y, p->properties.rotation.z) * float4x4::CreateTranslation(p->properties.position);
				m_vbuffer_particles[offset + i].worldMatrix = matrix.Transpose();
				m_vbuffer_particles[offset + i].color = p->properties.color;
			}
			});
	}
	// main thread
	float4x4 matrix;
	for (size_t i = 0; i < rest; i++)
	{
		int idx = threads * perThread + i;
		Particle* p = &m_particles[indices[idx]];
		matrix = float4x4::CreateScale(p->properties.scale) * float4x4::CreateFromYawPitchRoll(p->properties.rotation.x, p->properties.rotation.y, p->properties.rotation.z) * float4x4::CreateTranslation(p->properties.position);
		m_vbuffer_particles[idx].worldMatrix = matrix.Transpose();
		m_vbuffer_particles[idx].color = p->properties.color;
	}
	ThreadPool::getInstance()->WaitForAll();
	// fill buffer
	m_vbuffer_particles.updateBuffer();
}

void ParticleCache::updateParticles(double dt)
{
	Scene* scene = SceneItem::getScene();
	Profiler::start("Update Particles");
	for (size_t i = 0; i < m_particles.size(); i++)
	{
		Particle* p = &m_particles[i];
		if (p->isAlive()) {
			p->properties.timeleft = max(p->properties.timeleft - (float)dt, 0);
			if (!p->isAlive()) {
				// died this update call
				killParticle(i);
			}
			else {
				// update particle
				float lifetimeFactor = 1 - (p->properties.timeleft / p->properties.lifetime); // 0 = begin, 1 = end
				if (m_description.mapSizeToLifetime) {
					float middle = m_description.mapSize_middleFactor;
					float factor = (lifetimeFactor < middle ? lifetimeFactor / middle
						: (1 - lifetimeFactor) / (1 - middle));
					p->properties.scale = p->properties.startScale * factor;
				}
				if (m_description.mapColorToLifetime && m_description.colors.size() > 0) {
					float colCount = (float)m_description.colors.size() - 1;
					float f = lifetimeFactor * colCount;
					size_t colIdx = (int)f;
					float rest = f - colIdx;
					p->properties.color = Lerp<float3>(m_description.colors[colIdx], m_description.colors[colIdx + 1], rest);
				}

				// Rotation
				if (m_description.lookToVelocity) {
					p->properties.rotation = VectorToEulerAngles(p->properties.velocity);
				}

				// gravity
				p->properties.velocity += m_description.gravity * (float)dt;

				// intersection
				if (m_description.collideWithTerrain) {
					float3 rayPoint = p->properties.position, rayDir = p->properties.velocity;
					rayDir.Normalize();
					float rayLength = p->properties.velocity.Length() * (float)dt;
					float3 intersectionPoint, intersectionNormal;
					bool killP = false;
					if (scene->m_mc.raycast(rayPoint, rayDir, rayLength, intersectionPoint, intersectionNormal)) {
						// intersection
						if (m_description.destroyOnCollision) {
							killParticle(i);
							continue;
						}
						// bounce velocity
						p->properties.velocity = float3::Reflect(p->properties.velocity, intersectionNormal) * m_description.collisionBounce;
						// emit collision particles
						Transformation collisionTransform;
						collisionTransform.setPosition(intersectionPoint);
						collisionTransform.setRotation(VectorToEulerAngles(intersectionNormal));
						collisionTransform.setScale(p->properties.scale);
						for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++)
							p->emitters[iEmitter].onCollision(p->properties, collisionTransform);
					}
				}
				// movement
				p->properties.position += p->properties.velocity * (float)dt;
				p->properties.velocity += (float3(0.f) - p->properties.velocity) * (1 - (float)pow(1 - m_description.slowdown, dt));

				// update emitters
				//for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++) {
				//	p->emitters[iEmitter].onMovement(p->properties, dt);
				//}
			}
		}
	}
	Profiler::stop();
	// Update Emitters
	Profiler::start("Update Emitters");
	Transformation transform;
	for (size_t i = 0; i < m_particles.size(); i++)
	{
		Particle* p = &m_particles[i];
		if (p->isAlive() && p->emitters.size() > 0) {
			transform.setPosition(p->properties.position);
			transform.setRotation(VectorToEulerAngles(p->properties.velocity));
			transform.setScale(p->properties.scale);
			// update emitters
			for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++) {
				p->emitters[iEmitter].onMovement(p->properties, transform, dt);
			}
		}
	}
	Profiler::stop();
}

std::string ParticleCache::getIdentifier() const
{
	return m_identifier;
}

void ParticleCache::setIdentifier(std::string identifier)
{
	m_identifier = identifier;
}

size_t ParticleCache::getActiveParticles() const
{
	return m_activeParticles;
}

size_t ParticleCache::getParticleCapacity() const
{
	return m_particles.capacity();
}

std::vector<Emitter>& ParticleCache::getEmitters()
{
	return m_emitters;
}

void ParticleCache::emit(const ParticleProperties& particle, const Transformation& transform, size_t count)
{
	for (size_t iParticle = 0; iParticle < m_particles.size() && count > 0; iParticle++)
	{
		if (!m_particles[iParticle].isAlive()) {
			refreshParticle(iParticle, particle, transform);
			count--;
		}
	}
	if (count > 0) {
		size_t newSize = m_particles.size() + count;
		if (m_particles.size() < newSize) {
			m_particles.resize(newSize);
			emit(particle, transform, count);
		}
	}
}

void ParticleCache::update(double dt)
{
	updateParticles(dt);
}

void ParticleCache::draw()
{
	if (m_mesh.get()) {
		fillBuffer();

		// Fill draw instance
		m_mesh->fillPipelineInstance(*m_pipelineInstance.get());
		m_pipelineInstance->setVertexBuffer(2, m_vbuffer_particles);
		m_pipelineInstance->m_instanceCount = (UINT)m_activeParticles;
		m_pipelineInstance->m_startInstanceLocation = 0;
		// Push draw instance
		Graphics::getInstance()->pushPipelineInstance_Opaque(m_pipelineInstance);
	}
}

void ParticleCache::imgui_properties()
{
	ImGui::SetNextItemWidth(150);
	ImGui::InputText("Name", &m_identifier);
	ImGui::Separator();
	ImGui::Text("Particles: %i/%i", getActiveParticles(), getParticleCapacity());
	ImGui::Text("ParticleBuffer: %i/%i", m_vbuffer_particles.size(), m_vbuffer_particles.getBufferElementCapacity());
	ImGui::Separator();
	m_description.imgui_properties();
	if (ImGui::Button("Reload")) {
		updateMesh();
	}
}

void ParticleCache::clear()
{
	m_identifier = "NoName";
	m_particles.clear();
	m_vbuffer_particles.clear();
	m_vbuffer_particles.Reset();
	m_activeParticles = 0;
	m_emitters.clear();
	m_mesh.reset();
	m_description = ParticleDescription();
}

void ParticleCache::read(std::ifstream& file)
{
	clear();

	fileRead(file, m_identifier);
	m_description.read(file);
	updateMesh();

	size_t eCount;
	fileRead(file, eCount);
	m_emitters.resize(eCount);
	for (size_t i = 0; i < m_emitters.size(); i++)
		m_emitters[i].read(file);
}

void ParticleCache::write(std::ofstream& file)
{
	fileWrite(file, m_identifier);
	m_description.write(file);
	size_t eCount = m_emitters.size();
	fileWrite(file, eCount);
	for (size_t i = 0; i < m_emitters.size(); i++)
		m_emitters[i].write(file);
}

ParticleCache::ParticleCache()
{
	updateMesh();
	m_vbuffer_particles.init(D3D11_USAGE_DYNAMIC);
}

ParticleCache* Emitter::getLink() const
{
	return m_cache;
}

ParticleDescription::SpawnShape* ParticleDescription::getShape()
{
	return getShape(spawnType);
}

ParticleDescription::SpawnShape* ParticleDescription::getShape(SpawnType type)
{
	switch (type)
	{
	case ParticleDescription::SpawnType_Point:
		return &pointShape;
	case ParticleDescription::SpawnType_Sphere:
		return &sphereShape;
	case ParticleDescription::SpawnType_Box:
		return &boxShape;
	default:
		return nullptr;
	}
}

void ParticleDescription::imgui_properties()
{
	ImGui::PushItemWidth(150);
	ImGui::InputText("Mesh", &meshName);
	// spawn stuff
	ImGui::SetNextItemWidth(75);
	if (ImGui::BeginCombo("##SpawnType", getShape()->getName().c_str())) {
		for (size_t i = 0; i < 3; i++)
		{
			bool selected = (spawnType == i);
			if (ImGui::Selectable(getShape((SpawnType)i)->getName().c_str(), &selected)) {
				spawnType = (SpawnType)i;
			}
		}
		ImGui::EndCombo();
	}
	ImGui::SameLine();
	if (ImGui::TreeNode("Spawn Type")) {
		getShape()->imgui_properties();
		ImGui::TreePop();
	}
	// color
	if (ImGui::TreeNode("Coloring")) {
		ImGui::Checkbox("Map Colors to Lifetime", &mapColorToLifetime);
		if (ImGui::TreeNode("Colors")) {
			for (size_t i = 0; i < colors.size(); i++)
			{
				std::string colStr = "Color[" + std::to_string(i) + "]";
				ImGui::ColorEdit3(colStr.c_str(), (float*)&colors[i]);
				ImGui::SameLine();
				std::string btnStr = "Del##" + std::to_string(i);
				if (ImGui::Button(btnStr.c_str())) {
					colors.erase(colors.begin() + i);
					i--;
				}
			}
			if (ImGui::Button("Add"))
				colors.push_back(float3(1.f));
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}
	// Rotation
	if (ImGui::TreeNode("Rotation")) {
		ImGui::Checkbox("Look To Velocity", &lookToVelocity);
		ImGui::Checkbox("Random Rotation", &randomRotation);
		ImGui::InputFloat3("Rotation", (float*)&fixedRotation);
		ImGui::TreePop();
	}
	// Scale
	if (ImGui::TreeNode("Scaling")) {
		ImGui::DragFloatRange2("Scale Range", &scaleRange.x, &scaleRange.y, 0.01f, 0, 10, "Min: %.2f", "Max: %.2f");
		ImGui::Checkbox("##MapSizetoLifetime", &mapSizeToLifetime);
		ImGui::SameLine();
		if (ImGui::TreeNode("Map Scale to Lifetime")) {
			ImGui::SliderFloat("Transition Edge", &mapSize_middleFactor, 0, 1);
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}
	// Lifetime
	if (ImGui::TreeNode("Lifetime")) {
		ImGui::DragFloatRange2("Lifetime Range", &lifetimeRange.x, &lifetimeRange.y, 0.1f, 0, 10, "Min: %.1f", "Max: %.1f");
		ImGui::TreePop();
	}
	// velocity stuff
	if (ImGui::TreeNode("Velocity")) {
		ImGui::Checkbox("Inherit Velocity", &inheritVelocity);
		ImGui::InputFloat3("Direction", (float*)&velocityDirection);
		float2 velAngle = velocityAngleRange * (180.f / DirectX::XM_PI);
		if (ImGui::DragFloatRange2("Angle Range", &velAngle.x, &velAngle.y, 1, 0, 180, "Min: %.0f", "Max: %.0f")) {
			velocityAngleRange = velAngle * (DirectX::XM_PI / 180.f);
		}
		ImGui::DragFloatRange2("Intensity Range", &velocityIntensityRange.x, &velocityIntensityRange.y, 0.1f, 0, 20, "Min: %.1f", "Max: %.1f");
		ImGui::InputFloat3("Gravity", (float*)&gravity);
		ImGui::SliderFloat("Slowdown", &slowdown, 0, 1);
		ImGui::TreePop();
	}
	// collision
	ImGui::Checkbox("##collidewithterrain", &collideWithTerrain);
	ImGui::SameLine();
	if (ImGui::TreeNode("Collision")) {
		ImGui::Checkbox("Destroy On Collision", &destroyOnCollision);
		ImGui::SliderFloat("Bounce", &collisionBounce, 0, 1);
		ImGui::TreePop();
	}
	ImGui::PopItemWidth();
}

void ParticleDescription::read(std::ifstream& file)
{
	fileRead(file, spawnType);
	pointShape.read(file);
	sphereShape.read(file);
	boxShape.read(file);
	fileRead(file, colors);
	fileRead(file, lookToVelocity);
	fileRead(file, randomRotation);
	fileRead(file, fixedRotation);
	fileRead(file, scaleRange);
	fileRead(file, lifetimeRange);
	fileRead(file, inheritVelocity);
	fileRead(file, velocityDirection);
	fileRead(file, velocityAngleRange);
	fileRead(file, velocityIntensityRange);
	fileRead(file, gravity);
	fileRead(file, slowdown);
	fileRead(file, meshName);
	fileRead(file, collideWithTerrain);
	fileRead(file, destroyOnCollision);
	fileRead(file, collisionBounce);
	fileRead(file, mapSizeToLifetime);
	fileRead(file, mapSize_middleFactor);
	fileRead(file, mapColorToLifetime);
}

void ParticleDescription::write(std::ofstream& file)
{
	fileWrite(file, spawnType);
	pointShape.write(file);
	sphereShape.write(file);
	boxShape.write(file);
	fileWrite(file, colors);
	fileWrite(file, lookToVelocity);
	fileWrite(file, randomRotation);
	fileWrite(file, fixedRotation);
	fileWrite(file, scaleRange);
	fileWrite(file, lifetimeRange);
	fileWrite(file, inheritVelocity);
	fileWrite(file, velocityDirection);
	fileWrite(file, velocityAngleRange);
	fileWrite(file, velocityIntensityRange);
	fileWrite(file, gravity);
	fileWrite(file, slowdown);
	fileWrite(file, meshName);
	fileWrite(file, collideWithTerrain);
	fileWrite(file, destroyOnCollision);
	fileWrite(file, collisionBounce);
	fileWrite(file, mapSizeToLifetime);
	fileWrite(file, mapSize_middleFactor);
	fileWrite(file, mapColorToLifetime);
}