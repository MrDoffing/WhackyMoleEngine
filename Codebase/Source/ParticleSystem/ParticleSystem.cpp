#include "pch.h"
#include "ParticleSystem.h"
#include "Profiler.h"
#include "Scene.h"


bool ParticleSystem::cacheNameExists(std::string name) const
{
	for (size_t i = 0; i < m_caches.size(); i++)
	{
		if (m_caches[i]->getIdentifier() == name)
			return true;
	}
	return false;
}

std::string ParticleSystem::makeCacheNameUnique(std::string name) const
{
	if (!cacheNameExists(name))
		return name; // name doesnt exists
	// add index until name doesnt exists
	std::string formattedName = "";
	size_t tests = 1;
	while (formattedName == "")
	{
		std::string testName = name + "[" + std::to_string(tests++) + "]";
		if (!cacheNameExists(testName))
		{
			formattedName = testName;
			break;
		}
	}
	return formattedName;
}

std::string ParticleSystem::presetNameToPath(std::string presetName)
{
	return "Assets/ParticleSystemPresets/" + presetName + ".psd";
}

std::shared_ptr<ParticleCache> ParticleSystem::createCache()
{
	// create cache
	m_caches.push_back(std::make_shared<ParticleCache>());
	// set identifier
	m_caches.back()->setIdentifier(makeCacheNameUnique("Cache"));
	// link to scene
	m_caches.back()->link(SceneItem::getScene());
	// return created cache
	return m_caches.back();
}

void ParticleSystem::deleteCache(size_t idx)
{
	ParticleCache* cachePtr = m_caches[idx].get();
	// delete source emitters referencing deleted cache
	for (size_t i = 0; i < m_emitters.size(); i++)
	{
		if (m_emitters[i].getLink() == cachePtr)
		{
			m_emitters.erase(m_emitters.begin() + i);
			i--;
		}
	}
	// delete cache emitters referencing deleted cache
	for (size_t iCache = 0; iCache < m_caches.size(); iCache++)
	{
		std::vector<Emitter>& emitters = m_caches[iCache]->getEmitters();
		for (size_t iEmitter = 0; iEmitter < emitters.size(); iEmitter++)
		{
			if (m_caches[iCache].get() == cachePtr)
				continue; // skip itself
			if (emitters[iEmitter].getLink() == cachePtr)
			{
				// remove reference
				m_caches[iCache]->removeEmitter(iEmitter);
				iEmitter--;
			}
		}
	}
	// delete cache
	m_caches.erase(m_caches.begin() + idx);
	// fix selection
	m_selectedCache = (m_caches.size() == 0 ? -1 : Clamp<int>(m_selectedCache, 0, (int)m_caches.size() - 1));
}

void ParticleSystem::read(std::ifstream& file)
{
	clear();

	// read emitters
	size_t eCount;
	fileRead(file, eCount);
	m_emitters.resize(eCount);
	for (size_t i = 0; i < m_emitters.size(); i++)
		m_emitters[i].read(file);
	// read caches
	size_t cCount;
	fileRead(file, cCount);
	m_caches.reserve(cCount);
	for (size_t i = 0; i < cCount; i++)
	{
		std::shared_ptr<ParticleCache> cache = createCache();
		cache->read(file);
	}
	// fill source emitters
	for (size_t i = 0; i < m_emitters.size(); i++)
		m_emitters[i].link(m_caches);
	// fill cache emitters
	for (size_t iCache = 0; iCache < m_caches.size(); iCache++)
	{
		for (size_t iEmitter = 0; iEmitter < m_caches[iCache]->getEmitters().size(); iEmitter++)
		{
			m_caches[iCache]->getEmitters()[iEmitter].link(m_caches);
		}
	}
}

void ParticleSystem::write(std::ofstream& file)
{
	// emitters
	size_t eCount = m_emitters.size();
	fileWrite(file, eCount);
	for (size_t i = 0; i < m_emitters.size(); i++)
		m_emitters[i].write(file);
	// caches
	size_t cCount = m_caches.size();
	fileWrite(file, cCount);
	for (size_t i = 0; i < m_caches.size(); i++)
		m_caches[i]->write(file);
}

void ParticleSystem::read_sceneNode_internal(std::ifstream& file)
{
	std::string presetName;
	fileRead(file, presetName);
	if (presetName != "") {
		loadPreset(presetName);
	}
}

void ParticleSystem::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite(file, m_loadedPreset);
}

void ParticleSystem::_draw(const float4x4& matrix)
{
	for (size_t i = 0; i < m_caches.size(); i++)
		m_caches[i]->draw();
}

std::shared_ptr<ParticleCache> ParticleSystem::getCache(std::string identifier)
{
	// find cache
	for (size_t i = 0; i < m_caches.size(); i++)
	{
		if (m_caches[i]->getIdentifier() == identifier)
			return m_caches[i];
	}
	return std::shared_ptr<ParticleCache>(); // didnt find cache
}

std::shared_ptr<ParticleCache> ParticleSystem::getCache(int index)
{
	return m_caches[index];
}

size_t ParticleSystem::getCacheCount() const
{
	return m_caches.size();
}

Emitter& ParticleSystem::getEmitter(int index)
{
	return m_emitters[index];
}

size_t ParticleSystem::getEmitterCount() const
{
	return m_emitters.size();
}

DirectX::BoundingBox ParticleSystem::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

size_t ParticleSystem::getActiveParticles() const
{
	size_t count = 0;
	for (size_t i = 0; i < m_caches.size(); i++)
		count += m_caches[i]->getActiveParticles();
	return count;
}

void ParticleSystem::setEmitingState(bool state)
{
	m_isEmitting = state;
}

bool ParticleSystem::isEmiting() const
{
	return m_isEmitting;
}

void ParticleSystem::_update(double dt)
{
	Profiler::start("ParticleSystem");
	// calculate velocity
	m_velocity = (getPosition() - m_previousPosition) / (float)dt;
	m_previousPosition = getPosition();

	// update emitters
	if (m_isEmitting) {
		ParticleProperties particle;
		particle.position = getPosition();
		particle.velocity = m_velocity;
		for (size_t i = 0; i < m_emitters.size(); i++)
			m_emitters[i].onMovement(particle, *this, dt);
	}
	// update caches
	for (size_t i = 0; i < m_caches.size(); i++)
		m_caches[i]->update(dt);
	Profiler::stop();

	if (m_localMarkForDeletion && getActiveParticles() == 0)
		GameObject::markForDeletion();
}

void ParticleSystem::burst()
{
	// burst emitters
	if (m_isEmitting) {
		ParticleProperties particle;
		particle.position = getPosition();
		particle.velocity = m_velocity;
		for (size_t i = 0; i < m_emitters.size(); i++)
			m_emitters[i].onDeath(particle, *this);
	}
}

void ParticleSystem::imgui_properties()
{
	static std::string presetStr;
	ImGui::SetNextItemWidth(150);
	ImGui::InputText("Preset", &presetStr);
	ImGui::SameLine();
	if (ImGui::Button("Save"))
	{
		storePreset(presetStr);
	}
	ImGui::SameLine();
	if (ImGui::Button("Load"))
	{
		loadPreset(presetStr);
	}
	ImGui::Separator();
	Transformation::imgui_properties();
	ImGui::Separator();
	ImGui::BeginChild("ParticleSystemSettings", ImVec2(250, 0));
	{
		if (ImGui::Button("Burst")) {
			burst();
		}
		// Source Emitters
		for (size_t i = 0; i < m_emitters.size(); i++)
		{
			bool open = true;
			std::string treeStr = "Emitter[" + std::to_string(i) + "]";
			if (ImGui::CollapsingHeader(treeStr.c_str(), &open))
			{
				ImGui::BeginChild(("##"+std::to_string(i)).c_str(), ImVec2(0,80), true);
				ImGui::Indent(15);
				m_emitters[i].imgui_properties();
				ImGui::Unindent(15);
				ImGui::EndChild();
			}
			if (!open)
			{
				m_emitters.erase(m_emitters.begin() + i);
				i--;
			}
		}
		ImGui::Separator();
		// PS Chaches
		if (ImGui::Button("Create Cache", ImVec2(120, 20)))
		{
			createCache();
		}
		ImGui::SameLine();
		if (ImGui::Button("Delete", ImVec2(60, 20)))
		{
			if (m_selectedCache != -1)
			{
				deleteCache(m_selectedCache);
			}
		}
		if (ImGui::Button("Create Emitter", ImVec2(120, 20)))
		{
			if (m_selectedCache != -1)
			{
				m_emitters.push_back(Emitter(m_caches[m_selectedCache].get()));
			}
		}
		if (ImGui::BeginChild("Caches", ImVec2(0, 0), true))
		{
			for (size_t iCache = 0; iCache < m_caches.size(); iCache++)
			{
				ParticleCache* cache = m_caches[iCache].get();
				ImGui::PushID((int)iCache);
				ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;
				if (cache->getEmitters().size() == 0)
					flags |= ImGuiTreeNodeFlags_Leaf;
				bool selected = (m_selectedCache == iCache);
				if (selected)
					flags |= ImGuiTreeNodeFlags_Selected;
				bool nodeOpen = ImGui::TreeNodeEx((void*)cache, flags, cache->getIdentifier().c_str());
				if (ImGui::IsItemClicked())
					m_selectedCache = (int)iCache;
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
				if (nodeOpen)
				{
					std::vector<Emitter>& emitters = cache->getEmitters();
					for (size_t iEmitter = 0; iEmitter < cache->getEmitters().size(); iEmitter++)
					{
						std::string eStr = "E[" + std::to_string(iEmitter) + "]";
						bool emitterOpen = ImGui::TreeNode(eStr.c_str());
						ImGui::SameLine();
						std::string smBtnStr = "Del##" + std::to_string(iEmitter);
						if (ImGui::SmallButton(smBtnStr.c_str()))
						{
							cache->removeEmitter(iEmitter);
							iEmitter--;
						}
						if (emitterOpen)
						{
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
	if (m_selectedCache != -1)
	{
		m_caches[m_selectedCache]->imgui_properties();
	}
	ImGui::EndGroup();
}

void ParticleSystem::imgui_edit()
{
	if (ImGui::BeginTabBar("TabBar")) {
		if (ImGui::BeginTabItem("Transform")) {
			ObjectNode::imgui_properties(false, false, false);
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Description")) {
			imgui_properties();

			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
}

void ParticleSystem::clear()
{
	m_selectedCache = -1;
	m_caches.clear();
	m_emitters.clear();
	m_loadedPreset = "";
}

bool ParticleSystem::loadPreset(std::string presetName)
{
	std::ifstream file;
	std::string path = presetNameToPath(presetName);
	file.open(path, std::ios::binary);
	if (file.is_open())
	{
		read(file);
		m_loadedPreset = presetName;
		file.close();
		return true;
	}
	else
	{
		ErrorLogger::logWarning("(ParticleSystem::loadPreset) Failed loading particle system preset: " + path);
		return false;
	}
}

bool ParticleSystem::storePreset(std::string presetName)
{
	std::ofstream file;
	std::string path = presetNameToPath(presetName);
	file.open(path, std::ios::binary);
	if (file.is_open())
	{
		write(file);
		file.close();
		ErrorLogger::log("Saved PS preset: " + path);
		return true;
	}
	else
	{
		ErrorLogger::logWarning("(ParticleSystem::storePreset) Failed saving particle system preset: " + path);
		return false;
	}
}

void ParticleSystem::markForDeletion()
{
	m_localMarkForDeletion = true;
}

ParticleSystem::ParticleSystem() : GameObject(Identifier::GetClassID<ParticleSystem>(), PhysicsType::Static, false)
{
	ObjectNode::setNodeName("ParticleSystem");
}
