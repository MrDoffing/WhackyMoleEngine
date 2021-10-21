#include "pch.h"
#include "ParticleSystem.h"
#include "Graphics.h"
#include "MeshRepository.h"
#include "Profiler.h"
#include "Scene.h"
#include "fstreamLib.h"

void ParticleCache::killParticle(size_t idx)
{
	Particle* p = &m_particles[idx];
	// kill particle
	m_activeParticles--;
	p->properties.timeleft = 0;
	for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++)
		p->emitters[iEmitter].onDeath(p->properties);
}

void ParticleCache::refreshParticle(size_t idx, const ParticleProperties& particle)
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
		p->properties.rotation = vectorToEulerAngles(rpoint);
		p->properties.rotation.z = RandomFloat(0, DirectX::XM_2PI);
	}
	else
		p->properties.rotation = m_description.fixedRotation;

	// set position
	Transformation transform;
	transform.setPosition(particle.position);
	transform.lookTo(particle.velocity);
	float4x4 rotMatrix = transform.getRotationMatrix();
	float3 worldSpawn = m_description.getShape()->getSpawn(); // local
	worldSpawn = float3::Transform(worldSpawn, transform.getScalingMatrix());
	worldSpawn = float3::Transform(worldSpawn, rotMatrix);
	p->properties.position = transform.getPosition() + worldSpawn;

	// set velocity
	p->properties.velocity = (m_description.inheritVelocity ? particle.velocity : float3(0.f)); // set start vel
	float yRot = RandomFloat(m_description.velocityAngleRange.x, m_description.velocityAngleRange.y);
	float zRot = RandomFloat(0, DirectX::XM_2PI);
	float3 baseDir = m_description.velocityDirection;
	baseDir.Normalize();
	float3 forward = baseDir;
	float3 up = forward.Cross(float3(0, 1, 0)); // left or right
	up.Normalize();
	up = up.Cross(forward);
	up.Normalize();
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

	float4x4 matrix;
	size_t idx = 0;
	for (size_t i = 0; i < m_particles.size() && idx < m_activeParticles; i++)
	{
		Particle* p = &m_particles[i];
		if (p->isAlive()) {
			matrix = float4x4::CreateScale(p->properties.scale) * float4x4::CreateRotationZ(p->properties.rotation.z) * float4x4::CreateRotationX(p->properties.rotation.x) *
				float4x4::CreateRotationY(p->properties.rotation.y) * float4x4::CreateTranslation(p->properties.position);
			m_vbuffer_particles[idx].worldMatrix = matrix.Transpose();
			m_vbuffer_particles[idx].invTraWorldMatrix = matrix.Invert(); // double transpose
			m_vbuffer_particles[idx].color = p->properties.color;
			idx++;
		}
	}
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
			bool kill = false;
			if (!p->isAlive()) {
				// died this update call
				kill = true;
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
					int colIdx = (int)f;
					float rest = f - colIdx;
					p->properties.color = Lerp<float3>(m_description.colors[colIdx], m_description.colors[colIdx + 1], rest);
				}

				// Rotation
				if (m_description.lookToVelocity) {
					p->properties.rotation = vectorToEulerAngles(p->properties.velocity);
				}

				// gravity
				p->properties.velocity += m_description.gravity * dt;

				// intersection
				if (m_description.collideWithTerrain) {
					float3 rayPoint = p->properties.position, rayDir = p->properties.velocity;
					rayDir.Normalize();
					float rayLength = p->properties.velocity.Length() * dt;
					float3 intersectionPoint, intersectionNormal;
					bool killP = false;
					if (scene->m_mc.raycast(rayPoint, rayDir, rayLength, intersectionPoint, intersectionNormal)) {
						// intersection
						if (m_description.destroyOnCollision)
							kill = true;
						p->properties.velocity = float3::Reflect(p->properties.velocity, intersectionNormal) * m_description.collisionBounce;
					}
				}
				// movement
				p->properties.position += p->properties.velocity * dt;
				p->properties.velocity += (float3(0.f) - p->properties.velocity) * (1 - pow(1 - m_description.slowdown, dt));

				// update emitters
				//for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++) {
				//	p->emitters[iEmitter].onMovement(p->properties, dt);
				//}
			}
			if (kill)
				killParticle(i); // died this update call
		}
	}
	Profiler::stop();
	// Update Emitters
	Profiler::start("Update Emitters");
	for (size_t i = 0; i < m_particles.size(); i++)
	{
		Particle* p = &m_particles[i];
		if (p->isAlive()) {
			// update emitters
			for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++) {
				p->emitters[iEmitter].onMovement(p->properties, dt);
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

void ParticleCache::emit(const ParticleProperties& particle, size_t count)
{
	for (size_t iParticle = 0; iParticle < m_particles.size() && count > 0; iParticle++)
	{
		if (!m_particles[iParticle].isAlive()) {
			refreshParticle(iParticle, particle);
			count--;
		}
	}
	if (count > 0) {
		size_t newSize = m_particles.size() + count;
		if (m_particles.size() < newSize) {
			m_particles.resize(newSize);
			emit(particle, count);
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
		std::shared_ptr<MeshResource> resource = MeshRepository::getInstance()->get(m_description.meshName);
		m_mesh = nullptr;
		if (resource.get())
			m_mesh = resource->mesh;
	}
}

void ParticleCache::read(std::ifstream& file)
{
	fileRead(file, m_identifier);
	m_description.read(file);

	size_t eCount;
	fileRead(file, eCount);
	m_emitters.resize(eCount);
	for (size_t i = 0; i < m_emitters.size(); i++)
	{
		m_emitters[i].read(file);
	}
}

void ParticleCache::write(std::ofstream& file)
{
	fileWrite(file, m_identifier);
	m_description.write(file);
	size_t eCount = m_emitters.size();
	fileWrite(file, eCount);
	for (size_t i = 0; i < m_emitters.size(); i++)
	{
		m_emitters[i].write(file);
	}
}

void Emitter::onMovement(const ParticleProperties& particle, double dt)
{
	if (m_cache != nullptr && m_emitType == Emit_Trail) {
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
				m_timeAccumulation += dt;
				emits = floor(m_timeAccumulation * m_emitsPerSecond);
				m_timeAccumulation -= (float)emits / m_emitsPerSecond;
				break;
			case Emitter::Trail_Distance:
				if (m_emitsPerUnit == 0)
					break; // skip
				m_distanceAccumulation += (particle.position - previousParticle.position).Length();
				emits = floor(m_distanceAccumulation * m_emitsPerUnit);
				m_distanceAccumulation -= (float)emits / m_emitsPerUnit;
				break;
			}
			ParticleProperties interpolatedParticle;
			for (size_t i = 0; i < emits; i++)
			{
				float f = (float)i / emits;
				interpolatedParticle.position = Lerp<float3>(previousParticle.position, particle.position, f);
				interpolatedParticle.velocity = Lerp<float3>(previousParticle.velocity, particle.velocity, f);
				interpolatedParticle.color = Lerp<float3>(previousParticle.color, particle.color, f);
				m_cache->emit(interpolatedParticle);
			}
		}
	}
	previousParticle = particle;
}

void Emitter::onDeath(const ParticleProperties& particle)
{
	if (m_cache != nullptr && m_emitType == Emit_Death)
		m_cache->emit(particle, m_deathBurstCount);
}

void Emitter::onCollision(const ParticleProperties& particle)
{
	if (m_cache != nullptr && m_emitType == Emit_Collision)
		m_cache->emit(particle, m_collisionBurstCount);
}

void Emitter::imgui_properties()
{
	if (m_cache == nullptr)
		ImGui::Text("Cache: NULL");
	else
		ImGui::Text("Cache: %s", m_cache->getIdentifier().c_str());
	static std::string EmitTypeStr[EmitType::NrOfTypes] = { "Trail", "Death", "Collision" };
	ImGui::SetNextItemWidth(100);
	if (ImGui::BeginCombo("EmitType", EmitTypeStr[m_emitType].c_str())) {
		for (size_t i = 0; i < EmitType::NrOfTypes; i++)
		{
			bool selected = (m_emitType == i);
			if (ImGui::Selectable(EmitTypeStr[i].c_str(), selected)) {
				m_emitType = (EmitType)i;
			}
		}
		ImGui::EndCombo();
	}
	ImGui::PushItemWidth(75);
	switch (m_emitType)
	{
	case Emitter::Emit_Trail: {
		ImGui::SetNextItemWidth(100);
		static std::string TrailEmitTypeStr[TrailEmitType::NrOfTrailTypes] = { "Constant", "Distance" };
		if (ImGui::BeginCombo("TrailType", TrailEmitTypeStr[m_trailType].c_str())) {
			for (size_t i = 0; i < TrailEmitType::NrOfTrailTypes; i++)
			{
				bool selected = (m_trailType == i);
				if (ImGui::Selectable(TrailEmitTypeStr[i].c_str(), selected)) {
					m_trailType = (TrailEmitType)i;
				}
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

void Emitter::read(std::ifstream& file)
{
	fileRead(file, m_trailType);
	fileRead(file, m_emitType);
	fileRead(file, m_emitsPerSecond);
	fileRead(file, m_emitsPerUnit);
	fileRead(file, m_deathBurstCount);
	fileRead(file, m_collisionBurstCount);
	fileRead(file, m_timeAccumulation);
	fileRead(file, m_distanceAccumulation);
	fileRead(file, m_tempCacheID);
}

void Emitter::write(std::ofstream& file)
{
	fileWrite(file, m_trailType);
	fileWrite(file, m_emitType);
	fileWrite(file, m_emitsPerSecond);
	fileWrite(file, m_emitsPerUnit);
	fileWrite(file, m_deathBurstCount);
	fileWrite(file, m_collisionBurstCount);
	fileWrite(file, m_timeAccumulation);
	fileWrite(file, m_distanceAccumulation);
	std::string strID = m_cache->getIdentifier();
	fileWrite(file, strID);
}

Emitter::Emitter(ParticleCache* cache)
{
	m_cache = cache;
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
		if (ImGui::DragFloatRange2("Radius Range", &velAngle.x, &velAngle.y, 1, 0, 360, "Min: %.0f", "Max: %.0f")) {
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

void ParticleSystem::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_caches.size(); i++)
		m_caches[i]->draw();
}

DirectX::BoundingBox ParticleSystem::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

#include "IOHandler.h"
void ParticleSystem::update(double dt)
{
	if (IO::keyPressed(DirectX::Keyboard::Keys::P))
		setPosition(getScene()->m_player.getPosition());

	Profiler::start("ParticleSystem");
	ParticleProperties particle;
	particle.position = getPosition();
	particle.velocity = float3::Transform(float3(0, 0, 1), getRotationMatrix());

	Profiler::start("OnMovement");
	for (size_t i = 0; i < m_emitters.size(); i++)
		m_emitters[i].onMovement(particle, dt);
	Profiler::stop();
	Profiler::start("Update SubCaches");
	for (size_t i = 0; i < m_caches.size(); i++)
		m_caches[i]->update(dt);
	Profiler::stop();
	Profiler::stop();
}

void ParticleSystem::imgui_properties()
{
	ImGui::BeginChild("ParticleSystemSettings", ImVec2(250, 0));
	{
		// Source Emitters
		for (size_t i = 0; i < m_emitters.size(); i++)
		{
			bool open = true;
			std::string treeStr = "Emitter[" + std::to_string(i) + "]";
			if (ImGui::CollapsingHeader(treeStr.c_str(), &open)) {
				ImGui::Indent(15);
				m_emitters[i].imgui_properties();
				ImGui::Unindent(15);
			}
			if (!open) {
				m_emitters.erase(m_emitters.begin() + i);
				i--;
			}
		}
		ImGui::Separator();
		// PS Chaches
		if (ImGui::Button("Create Cache", ImVec2(120, 20))) {
			m_caches.push_back(std::make_shared<ParticleCache>());
			std::string name = "PS[" + std::to_string(m_cacheIDCounter++) + "]";
			m_caches.back()->setIdentifier(name);
			m_caches.back()->link(SceneItem::getScene());
		}
		ImGui::SameLine();
		if (ImGui::Button("Delete", ImVec2(60, 20))) {
			if (m_selectedCache != -1) {
				m_caches.erase(m_caches.begin() + m_selectedCache);
				m_selectedCache = (m_caches.size() == 0 ? -1 : Clamp<int>(m_selectedCache, 0, m_caches.size() - 1));
			}
		}
		if (ImGui::Button("Create Emitter", ImVec2(120, 20))) {
			if (m_selectedCache != -1) {
				m_emitters.push_back(Emitter(m_caches[m_selectedCache].get()));
			}
		}
		if (ImGui::BeginChild("Caches", ImVec2(0, 0), true)) {
			for (size_t iCache = 0; iCache < m_caches.size(); iCache++)
			{
				ParticleCache* cache = m_caches[iCache].get();
				ImGui::PushID(iCache);
				ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
				if (cache->getEmitters().size() == 0)
					flags |= ImGuiTreeNodeFlags_Leaf;
				bool selected = (m_selectedCache == iCache);
				if (selected)
					flags |= ImGuiTreeNodeFlags_Selected;
				bool nodeOpen = ImGui::TreeNodeEx((void*)cache, flags, cache->getIdentifier().c_str());
				if (ImGui::IsItemClicked())
					m_selectedCache = iCache;
				if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
				{
					ImGui::SetDragDropPayload("CacheReference", &cache, sizeof(cache));
					ImGui::Text("Cache Ref (%s)", cache->getIdentifier().c_str());
					ImGui::EndDragDropSource();
				}
				if (ImGui::BeginDragDropTarget())
				{
					const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CacheReference");
					if (payload)
					{
						ParticleCache* payload_cache = *(ParticleCache**)payload->Data;
						cache->getEmitters().push_back(Emitter(payload_cache));
					}
					ImGui::EndDragDropTarget();
				}
				if (nodeOpen) {
					std::vector<Emitter>& emitters = cache->getEmitters();
					for (size_t iEmitter = 0; iEmitter < cache->getEmitters().size(); iEmitter++)
					{
						std::string eStr = "E[" + std::to_string(iEmitter) + "]";
						bool emitterOpen = ImGui::TreeNode(eStr.c_str());
						ImGui::SameLine();
						std::string smBtnStr = "Del##" + std::to_string(iEmitter);
						if (ImGui::SmallButton(smBtnStr.c_str())) {
							emitters.erase(emitters.begin() + iEmitter);
							iEmitter--;
						}
						if (emitterOpen) {
							if (emitters.size() > 0)
								emitters[iEmitter].imgui_properties();
							ImGui::TreePop();
						}
					}
					ImGui::TreePop();
				}
				ImGui::PopID();
			}
		}
		ImGui::EndChild();
	}
	ImGui::EndChild();
	ImGui::SameLine();
	ImGui::BeginGroup();
	if (m_selectedCache != -1) {
		m_caches[m_selectedCache]->imgui_properties();
	}
	ImGui::EndGroup();
}

void ParticleSystem::loadPreset(std::string presetName)
{
}

void ParticleSystem::storePreset(std::string presetName)
{
	//std::ifstream file;
	//file.open();

	//size_t eCount = m_emitters.size();
	//fileWrite();
}

ParticleSystem::ParticleSystem() : GameObject(Identifier::GetClassID<ParticleSystem>())
{
}
