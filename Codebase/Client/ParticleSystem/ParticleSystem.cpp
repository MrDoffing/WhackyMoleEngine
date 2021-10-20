#include "pch.h"
#include "ParticleSystem.h"
#include "Graphics.h"
#include "MeshRepository.h"

void ParticleCache::refreshParticle(size_t idx, Transformation transform)
{
	m_activeParticles++;
	Particle* p = &m_particles[idx];
	p->emitters = m_emitters;

	// set lifetime
	p->lifetime = RandomFloat(m_description.lifetimeRange.x, m_description.lifetimeRange.y);
	p->timeleft = p->lifetime;

	// set color
	p->color = (m_description.colors.size() == 0)
		? float3(1.f)
		: m_description.colors[rand() % m_description.colors.size()];

	// set scale
	p->scale = RandomFloat(m_description.scaleRange.x, m_description.scaleRange.y);

	// set position
	float4x4 rotMatrix = transform.getRotationMatrix();
	float3 worldSpawn = m_description.getShape()->getSpawn(); // local
	worldSpawn = float3::Transform(worldSpawn, transform.getScalingMatrix());
	worldSpawn = float3::Transform(worldSpawn, rotMatrix);
	p->position = transform.getPosition() + worldSpawn;

	// set velocity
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
	p->velocity = dir * velocityIntensity;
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
			matrix = float4x4::CreateScale(p->scale) * float4x4::CreateRotationZ(p->rotation.z) * float4x4::CreateRotationX(p->rotation.x) *
				float4x4::CreateRotationY(p->rotation.y) * float4x4::CreateTranslation(p->position);
			m_vbuffer_particles[idx].worldMatrix = matrix.Transpose();
			m_vbuffer_particles[idx].invTraWorldMatrix = matrix.Invert(); // double transpose
			m_vbuffer_particles[idx].color = p->color;
			idx++;
		}
	}
	m_vbuffer_particles.updateBuffer();
}

void ParticleCache::updateParticles(double dt)
{
	Transformation transform;
	for (size_t i = 0; i < m_particles.size(); i++)
	{
		Particle* p = &m_particles[i];
		if (p->isAlive()) {
			transform.setPosition(p->position);
			transform.lookTo(p->velocity);
			transform.setScale(p->scale);

			p->timeleft = max(p->timeleft - (float)dt, 0);
			if (!p->isAlive()) { // died this update call
				// kill particle
				m_activeParticles--;
				for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++)
					p->emitters[iEmitter].onDeath(transform);
			}
			else {
				// update particle
				p->velocity += m_description.gravity * dt;
				p->position += p->velocity * dt;
				p->velocity += (float3(0.f) - p->velocity) * (1 - pow(1 - m_description.slowdown, dt));

				// update emitters
				for (size_t iEmitter = 0; iEmitter < p->emitters.size(); iEmitter++) {
					p->emitters[iEmitter].onMovement(transform, dt);
				}
			}
		}
	}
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

void ParticleCache::emit(Transformation transform, size_t count)
{
	for (size_t iParticle = 0; iParticle < m_particles.size() && count > 0; iParticle++)
	{
		if (!m_particles[iParticle].isAlive()) {
			refreshParticle(iParticle, transform);
			count--;
		}
	}
	if (count > 0) {
		size_t newSize = m_particles.size() + count;
		if (m_particles.size() < newSize) {
			m_particles.resize(newSize);
			emit(transform, count);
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

void Emitter::onMovement(Transformation transform, double dt)
{
	if (m_cache != nullptr && m_emitType == Emit_Trail) {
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
			m_distanceAccumulation += (transform.getPosition() - previousTransform.getPosition()).Length();
			emits = floor(m_distanceAccumulation * m_emitsPerUnit);
			m_distanceAccumulation -= (float)emits / m_emitsPerUnit;
			break;
		}
		Transformation emitTransform;
		for (size_t i = 0; i < emits; i++)
		{
			float f = (float)i / emits;
			emitTransform.setPosition(Lerp<float3>(previousTransform.getPosition(), transform.getPosition(), f));
			emitTransform.setRotation(Lerp<float3>(previousTransform.getRotation(), transform.getRotation(), f));
			emitTransform.setScale(Lerp<float3>(previousTransform.getScale(), transform.getScale(), f));
			m_cache->emit(emitTransform);
		}
	}
	previousTransform = transform;
}

void Emitter::onDeath(Transformation transform)
{
	if (m_cache != nullptr && m_emitType == Emit_Death)
		m_cache->emit(transform, m_deathBurstCount);
}

void Emitter::onCollision(Transformation transform)
{
	if (m_cache != nullptr && m_emitType == Emit_Collision)
		m_cache->emit(transform, m_collisionBurstCount);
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
		if (ImGui::BeginCombo("TrailEmitType", TrailEmitTypeStr[m_trailType].c_str())) {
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
			ImGui::SliderFloat("Emits Per Seconds", &m_emitsPerSecond, 0, 100);
			break;
		case Emitter::Trail_Distance:
			ImGui::SliderFloat("Emits Per Distance Unit", &m_emitsPerUnit, 0, 100);
			break;
		}
		break;
	}
	case Emitter::Emit_Death:
		ImGui::InputInt("Burst Count", &m_deathBurstCount);
		break;
	case Emitter::Emit_Collision:
		ImGui::InputInt("Burst Count", &m_collisionBurstCount);
		break;
	}
	ImGui::PopItemWidth();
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
	if (ImGui::BeginCombo("Spawn Type",getShape()->getName().c_str())) {
		for (size_t i = 0; i < 3; i++)
		{
			bool selected = (spawnType == i);
			if (ImGui::Selectable(getShape((SpawnType)i)->getName().c_str(), &selected)) {
				spawnType = (SpawnType)i;
			}
		}
		ImGui::EndCombo();
	}
	getShape()->imgui_properties();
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
	ImGui::DragFloatRange2("Scale Range", &scaleRange.x, &scaleRange.y);
	ImGui::DragFloatRange2("Lifetime Range", &lifetimeRange.x, &lifetimeRange.y);
	if (ImGui::TreeNode("Velocity")) {
		ImGui::InputFloat3("Direction", (float*)&velocityDirection);
		float2 velAngle = velocityAngleRange * (180.f / DirectX::XM_PI);
		if (ImGui::DragFloatRange2("Radius Range", &velAngle.x, &velAngle.y)) {
			velocityAngleRange = velAngle * (DirectX::XM_PI / 180.f);
		}
		ImGui::DragFloatRange2("Intensity Range", &velocityIntensityRange.x, &velocityIntensityRange.y);
		ImGui::TreePop();
	}
	ImGui::InputFloat3("Gravity", (float*)&gravity);
	ImGui::SliderFloat("Slowdown", &slowdown, 0, 1);
	ImGui::PopItemWidth();
}

void ParticleSystem::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_caches.size(); i++)
		m_caches[i]->draw();
}

void ParticleSystem::update(double dt)
{
	for (size_t i = 0; i < m_emitters.size(); i++)
		m_emitters[i].onMovement(*this, dt);
	for (size_t i = 0; i < m_caches.size(); i++)
		m_caches[i]->update(dt);
}

void ParticleSystem::imgui_properties()
{
	ImGui::BeginChild("ParticleSystemSettings", ImVec2(200, 0));
	{
		//for (size_t i = 0; i < m_emitters.size(); i++)
		//{
		//	std::string treeStr = "Emitter[" + std::to_string(i) + "]";
		//	bool nodeOpen = ImGui::TreeNode(treeStr.c_str());
		//	if (nodeOpen) {
		//		m_emitters[i].imgui_properties();
		//		if (ImGui::Button("Del")) {
		//			m_emitters.erase(m_emitters.begin() + i);
		//			i--;
		//		}
		//		ImGui::TreePop();
		//	}
		//}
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
		if (ImGui::Button("Create Cache", ImVec2(120, 20))) {
			m_caches.push_back(std::make_shared<ParticleCache>());
			std::string name = "PS[" + std::to_string(m_cacheIDCounter++) + "]";
			m_caches.back()->setIdentifier(name);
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
		if (ImGui::BeginChild("Caches", ImVec2(200, 0), true)) {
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
					for (size_t iEmitter = 0; iEmitter < cache->getEmitters().size(); iEmitter++)
					{
						std::string eStr = "E[" + std::to_string(iEmitter) + "]";
						if (ImGui::TreeNode(eStr.c_str())) {
							cache->getEmitters()[iEmitter].imgui_properties();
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
