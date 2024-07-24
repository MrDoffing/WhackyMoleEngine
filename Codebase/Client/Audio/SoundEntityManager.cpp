#include "pch.h"
#include "SoundEntityManager.h"
#include "filesystemHelper.h"

SoundEntityManager SoundEntityManager::m_this;

SoundEntityManager& SoundEntityManager::getInstance()
{
	return m_this;
}

void SoundEntityManager::update(double dt)
{
	for (auto iter = m_this.m_entityRefs.begin(); iter != m_this.m_entityRefs.end(); iter++)
		(*iter)->update(dt);
}

void SoundEntityManager::addRef(SoundEntity* ref)
{
	m_this.m_entityRefs.push_back(ref);
}

void SoundEntityManager::delRef(SoundEntity* ref)
{
	for (auto iter = m_this.m_entityRefs.begin(); iter != m_this.m_entityRefs.end(); iter++)
	{
		if ((*iter) == ref) {
			m_this.m_entityRefs.erase(iter);
			break;
		}
	}
}

void SoundEntityManager::imgui_soundEntityEditor()
{
	std::string assetPath = SoundEntityRepository::getInstance()->getPath();
	std::string assetEndian = SOUND_ENTITY_ENDIAN;
	ImGui::Text("Entities: %i", m_entityRefs.size());
	ImGui::SameLine();
	SimpleImGui::HelpMarker("Number of existing sound entity objects");
	ImGui::Separator();
	static std::string inputField;
	static std::string activeEntityName;
	static std::string activeEntityPath;
	static SoundEntityDesc activeEntityDesc;
	if (ImGui::InputText("##InputField", &inputField, ImGuiInputTextFlags_EnterReturnsTrue)) {
		activeEntityName = inputField;
		activeEntityPath = assetPath + inputField;
		activeEntityDesc.read(activeEntityPath);
	}
	ImGui::SameLine();
	if (ImGui::BeginCombo("Browse", nullptr, ImGuiComboFlags_NoPreview)) {
		// fetch SED list
		std::vector<std::string> files;
		SimpleFilesystem::readDirectory(assetPath, files);
		SimpleFilesystem::cutEnding(files);

		// imgui list of SEDs
		for (size_t i = 0; i < files.size(); i++)
		{
			bool isSelected = (files[i] == inputField);
			if (ImGui::Selectable(files[i].c_str(), isSelected)) {
				inputField = files[i];

				activeEntityName = inputField;
				activeEntityPath = assetPath + inputField + "." + assetEndian;
				activeEntityDesc.read(activeEntityPath);
			}
		}
		ImGui::EndCombo();
	}
	if (ImGui::Button("Create New")) {
		SoundEntityDesc desc;
		std::string path = assetPath + inputField + "." + assetEndian;
		desc.write(path);
	}
	ImGui::Separator();
	ImGui::Text("SED: %s", activeEntityName.c_str());
	std::string pre_jsonString = activeEntityDesc.asJsonString();
	activeEntityDesc.imgui_edit();
	std::string cur_jsonString = activeEntityDesc.asJsonString();
	bool jsonDifference = (pre_jsonString != cur_jsonString);
	if(jsonDifference && activeEntityName != "") { // Auto save
		std::string path = assetPath + activeEntityName + "." + assetEndian;
		activeEntityDesc.write(path);
	}
	if (ImGui::TreeNode("Preview JSON")) {
		ImGui::InputTextMultiline("##PreviewMultiInput", &cur_jsonString, ImVec2(500, 300), ImGuiInputTextFlags_ReadOnly);
		ImGui::TreePop();
	}
}
