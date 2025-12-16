#include "pch.h"
#include "SoundEntityManager.h"
#include "filesystemHelper.h"
#include "IOHandler.h"

SoundEntityManager SoundEntityManager::m_this;

std::string SoundEntityManager::asFullPath(std::string sedName)
{
	const std::string assetPath = SoundEntityRepository::getInstance()->getPath();
	const std::string assetEndian = SOUND_ENTITY_ENDIAN;
	return assetPath + sedName + "." + assetEndian;
}

std::string SoundEntityManager::findDuplicationName(std::string filename) const
{
	std::string tmpName = filename;
	int counter = 0;
	while (std::filesystem::exists(asFullPath(tmpName)))
	{
		counter++;
		tmpName = filename + "(" + std::to_string(counter) + ")";
	}
	return tmpName;
}

void SoundEntityManager::updateSEDEditor(SEDEditor& editor, bool& requestClose)
{
	std::string windowTitle = "SED: " + editor.soundEntityName;
	bool winOpen = true;
	if (ImGui::Begin(windowTitle.c_str(), &winOpen, ImGuiWindowFlags_AlwaysAutoResize)) {
		// Description editor
		std::string pre_jsonString = editor.description.asJsonString();
		editor.description.imgui_edit();
		std::string cur_jsonString = editor.description.asJsonString();
		bool jsonDifference = (pre_jsonString != cur_jsonString);
		if (jsonDifference && editor.soundEntityName != "") { // Auto save
			std::string path = asFullPath(editor.soundEntityName);
			editor.description.write(path);
		}
		// Button tester
		if (ImGui::Button("Play")) {
			editor.tester.play();
		}
		ImGui::SameLine();
		if (ImGui::Button("Stop")) {
			editor.tester.stop();
		}
		if (editor.tester.isPlaying()) {
			ImGui::SameLine();
			ImGui::Text("Is Playing!");
		}
		// Preview
		if (ImGui::TreeNode("Preview JSON")) {
			ImGui::InputTextMultiline("##PreviewMultiInput", &cur_jsonString, ImVec2(500, 300), ImGuiInputTextFlags_ReadOnly);
			ImGui::TreePop();
		}
	}
	ImGui::End();
	if (!winOpen) {
		requestClose = true;
	}
	else {
		requestClose = false;
	}
}

SoundEntityManager& SoundEntityManager::getInstance()
{
	return m_this;
}

void SoundEntityManager::update(float dt)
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
	const std::string assetPath = SoundEntityRepository::getInstance()->getPath();
	ImGui::Text("Entities: %i", m_entityRefs.size());
	ImGui::SameLine();
	SimpleImGui::HelpMarker("Number of existing sound entity objects");
	ImGui::Separator();

	if (!m_tex_init) {
		m_tex_init = true;
		m_tex = TextureRepository::getInstance()->get("documentIcon.png");
	}
	if (m_tex.isLoaded()) {
		// Texture
		Texture& tex = m_tex.get();
		float texAspectRatio = (float)tex.getSize().y / tex.getSize().x;

		// fetch SED list
		std::vector<std::string> files;
		SimpleFilesystem::readDirectory(assetPath, files);
		SimpleFilesystem::filterByEnding(files, std::string(SOUND_ENTITY_ENDIAN));
		SimpleFilesystem::cutEnding(files);

		const float iconWidth = 40;
		ImVec2 iconSize(iconWidth, iconWidth * texAspectRatio);
		static int hoveringFileIndex = -1;
		static int selectedFileIndex = -1;
		bool isAnyHovered = false;
		bool openPopup = false;
		if (ImGui::BeginChild("ItemWindow", ImVec2(550, 400), true)) {
			for (size_t i = 0; i < files.size(); i++)
			{
				std::string fullFilename = files[i];
				std::string filename = files[i];
				ImVec2 windowSize(iconSize.x + 60, iconSize.y + 45);
				ImVec2 textSize = ImGui::CalcTextSize(filename.c_str(), nullptr, false, windowSize.x - 10);
				/* Used to shorten name with ... to fit in frame */
				//std::string tempFilename = filename;
				//while (textSize.x > windowSize.x - 10 && tempFilename.length() > 0)
				//{
				//	tempFilename = tempFilename.substr(0, tempFilename.length() - 1);
				//	filename = tempFilename + "...";
				//	textSize = ImGui::CalcTextSize(filename.c_str());
				//}

				bool isHovered = (hoveringFileIndex == i);
				bool isSelected = (selectedFileIndex == i);
				int stylePopCount = 0;
				if (isHovered) {
					ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.3f, 0.3f, 0.3f, 1.f));
					stylePopCount++;
				}
				if (!isSelected) {
					ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1, 1, 1, 0.f));
					stylePopCount++;
				}
				if (ImGui::BeginChild(std::to_string(i).c_str(), windowSize, true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
					if (ImGui::IsWindowHovered()) {
						isAnyHovered = true;
						hoveringFileIndex = static_cast<int>(i);
						if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
							selectedFileIndex = (isSelected ? -1 : static_cast<int>(i));
						}
						if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
							selectedFileIndex = static_cast<int>(i);
							openPopup = true;
						}
					}
					ImGui::SetCursorPosX((windowSize.x - iconSize.x) * 0.5f);
					ImGui::Image(tex.getSRV().Get(), iconSize);
					ImGui::SetCursorPosX((windowSize.x - textSize.x) * 0.5f);
					ImGui::TextWrapped(filename.c_str());
					if (ImGui::IsItemHovered()) {
						ImGui::BeginTooltip();
						ImGui::Text(fullFilename.c_str());
						ImGui::EndTooltip();
					}
				}
				ImGui::EndChild();
				ImGui::PopStyleColor(stylePopCount);
				bool isLast = (i == files.size() - 1);
				bool isFifth = ((i + 1) % 5 == 0);
				bool newRow = (isFifth && !isLast);
				if (!newRow)
					ImGui::SameLine();
			}
		}
		ImGui::EndChild();
		if (!isAnyHovered) {
			hoveringFileIndex = -1;
		}

		bool file_del = false;
		bool file_rename = false;
		static std::string fileRenameInput;
		if (selectedFileIndex != -1 && IO::get()->keyReleased(DirectX::Keyboard::Delete)) {
			file_del = true;
		}
		if (openPopup)
			ImGui::OpenPopup("ContextMenu");
		if (ImGui::BeginPopup("ContextMenu")) {
			if (ImGui::MenuItem("Edit")) {
				m_sedEditors.push_back(SEDEditor(files[selectedFileIndex]));
			}
			if (ImGui::MenuItem("Rename")) {
				file_rename = true;
				fileRenameInput = files[selectedFileIndex];
			}
			if (ImGui::MenuItem("Duplicate")) {
				std::string duplicatedFileName = findDuplicationName(files[selectedFileIndex]);
				std::string sourcePath = asFullPath(files[selectedFileIndex]);
				std::string targetPath = asFullPath(duplicatedFileName);
				if (!std::filesystem::copy_file(sourcePath, targetPath))
					ErrorLogger::logWarning("Failed copying file: " + sourcePath);
			}
			if (ImGui::MenuItem("Delete")) {
				file_del = true;
			}
			ImGui::EndPopup();
		}
		if (file_del)
			ImGui::OpenPopup("FileDelete");
		if (ImGui::BeginPopupModal("FileDelete", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			ImGui::Text("Are you sure you want to delete \"%s\"?", files[selectedFileIndex].c_str());
			if (ImGui::Button("Yes!")) {
				std::string filePath = asFullPath(files[selectedFileIndex]);
				std::remove(filePath.c_str());
				ImGui::CloseCurrentPopup();
			}
			if (ImGui::Button("No!"))
				ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
		if (file_rename) {
			fileRenameInput = files[selectedFileIndex];
			ImGui::OpenPopup("FileRename");
		}
		if (ImGui::BeginPopupModal("FileRename", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			ImGui::Text("Rename File: %s", files[selectedFileIndex].c_str());
			if (ImGui::InputText("Name", &fileRenameInput, ImGuiInputTextFlags_EnterReturnsTrue)) {
				if (fileRenameInput != "") {
					std::string oldFilePath = asFullPath(files[selectedFileIndex]);
					std::string newFilePath = asFullPath(fileRenameInput);
					if (std::rename(oldFilePath.c_str(), newFilePath.c_str()) != 0)
						ErrorLogger::logWarning("Failed renaming file: " + oldFilePath);
				}
				ImGui::CloseCurrentPopup();
			}
			if (ImGui::Button("Close"))
				ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
	}

	for (size_t i = 0; i < m_sedEditors.size(); i++)
	{
		SEDEditor& editor = m_sedEditors[i];
		bool requestDelete = false;
		updateSEDEditor(editor, requestDelete);
		if (requestDelete) {
			m_sedEditors.erase(m_sedEditors.begin() + i);
			i--;
		}
	}
}
