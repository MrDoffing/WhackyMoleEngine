#include "pch.h"
#include "SoundEntityDesc.h"
#include "JsonCpp/include/json/json.h"
#include "filesystemHelper.h"

void SoundEntityDesc::read(std::ifstream& file)
{
	// Set locale to C to ensure locale-independent number parsing (avoids comma decimal separator issues)
	std::locale oldLocale = std::locale::global(std::locale("C"));
	Json::Value node_root;
	file >> node_root;
	std::locale::global(oldLocale); // Restore previous locale
	// Looping
	m_looping = node_root.get("isLooping", m_looping).asBool();
	// Effect
	const Json::Value& node_effect = node_root["effect"];
	m_effect.m_enabled = !node_effect.isNull();
	if (m_effect.m_enabled) {
		// Attenuation
		const Json::Value& node_effect_attenuation = node_effect["attenuation"];
		m_effect.m_attenuation.m_func = AttenuationFunc::AsEnum(node_effect_attenuation.get("func", "").asString());
		m_effect.m_attenuation.m_rolloff = node_effect_attenuation.get("rolloff", m_effect.m_attenuation.m_rolloff).asFloat();
		m_effect.m_attenuation.m_offset = node_effect_attenuation.get("offset", m_effect.m_attenuation.m_offset).asFloat();
		// Clamp
		const Json::Value& node_effect_attenuation_clamp = node_effect_attenuation["clamp"];
		m_effect.m_attenuation.m_clamp.m_enabled = !node_effect_attenuation_clamp.isNull();
		if (m_effect.m_attenuation.m_clamp.m_enabled) {
			m_effect.m_attenuation.m_clamp.m_max = node_effect_attenuation_clamp.get("max", m_effect.m_attenuation.m_clamp.m_max).asFloat();
			m_effect.m_attenuation.m_clamp.m_min = node_effect_attenuation_clamp.get("min", m_effect.m_attenuation.m_clamp.m_min).asFloat();
			m_effect.m_attenuation.m_clamp.m_maxEnd = node_effect_attenuation_clamp.get("maxEnd", m_effect.m_attenuation.m_clamp.m_maxEnd).asFloat();
			m_effect.m_attenuation.m_clamp.m_minStart = node_effect_attenuation_clamp.get("minStart", m_effect.m_attenuation.m_clamp.m_minStart).asFloat();
		}
		// Muffle
		const Json::Value& node_effect_muffle = node_effect["muffle"];
		m_effect.m_muffle.m_minVolume = node_effect_muffle.get("minVolume", m_effect.m_muffle.m_minVolume).asFloat();
		m_effect.m_muffle.m_minPitch = node_effect_muffle.get("minPitch", m_effect.m_muffle.m_minPitch).asFloat();
	}
	// Culling
	const Json::Value& node_culling = node_root["culling"];
	m_culling.m_enabled = !node_culling.isNull();
	if (m_culling.m_enabled) {
		m_culling.m_threshold = node_culling.get("threshold", m_culling.m_threshold).asFloat();
	}
	// Time Offset
	m_timeOffset = node_root.get("timeOffset", false).asFloat();
	// Items
	const Json::Value& node_items = node_root["items"];
	m_items.resize(node_items.size());
	for (UINT32 i = 0; i < node_items.size(); i++)
	{
		SoundEntityDesc::Item& item = m_items[i];
		const Json::Value& node_item = node_items[i];
		item.m_soundPath = node_item.get("sound", item.m_soundPath).asString();
		const Json::Value& node_item_pitch = node_item["pitch"];
		if (node_item_pitch.isObject()) { // range pitch
			item.m_pitchRange.x = node_item_pitch.get("min", item.m_pitchRange.x).asFloat();
			item.m_pitchRange.y = node_item_pitch.get("max", item.m_pitchRange.y).asFloat();
		}
		else if (node_item_pitch.type() == Json::ValueType::realValue) { // fixed pitch
			float pitch = node_item_pitch.asFloat();
			item.m_pitchRange = float2(pitch, pitch);
		}
		item.m_volume = node_item.get("volume", item.m_volume).asFloat();
	}
}

void SoundEntityDesc::write(std::ofstream& file)
{
	file << asJsonString();
}

bool SoundEntityDesc::read(std::string path)
{
	std::ifstream file(path);
	bool success = file.is_open();
	if (success) {
		read(file);
		file.close();
	}
	else
		ErrorLogger::logError("Failed reading from path: " + path);
	return success;
}

bool SoundEntityDesc::write(std::string path)
{
	std::ofstream file(path);
	bool success = file.is_open();
	if (success) {
		write(file);
		file.close();
	}
	else
		ErrorLogger::logError("Failed writing to path: " + path);
	return success;
}

std::string SoundEntityDesc::asJsonString() const
{
	Json::Value node_root;
	// Looping
	node_root["isLooping"] = m_looping;
	// Effect
	Json::Value& node_effect = node_root["effect"];
	if (m_effect.m_enabled) {
		// Attenuation
		Json::Value& node_effect_attenuation = node_effect["attenuation"];
		node_effect_attenuation["func"] = AttenuationFunc::AsString(m_effect.m_attenuation.m_func);
		node_effect_attenuation["rolloff"] = m_effect.m_attenuation.m_rolloff;
		node_effect_attenuation["offset"] = m_effect.m_attenuation.m_offset;
		// Func Clamp
		Json::Value& node_effect_attenuation_clamp = node_effect_attenuation["clamp"];
		if (m_effect.m_attenuation.m_clamp.m_enabled) {
			node_effect_attenuation_clamp["max"] = m_effect.m_attenuation.m_clamp.m_max;
			node_effect_attenuation_clamp["min"] = m_effect.m_attenuation.m_clamp.m_min;
			node_effect_attenuation_clamp["maxEnd"] = m_effect.m_attenuation.m_clamp.m_maxEnd;
			node_effect_attenuation_clamp["minStart"] = m_effect.m_attenuation.m_clamp.m_minStart;
		}
		// Muffle
		Json::Value& node_effect_muffle = node_effect["muffle"];
		node_effect_muffle["minVolume"] = m_effect.m_muffle.m_minVolume;
		node_effect_muffle["minPitch"] = m_effect.m_muffle.m_minPitch;
	}
	// Culling
	Json::Value& node_culling = node_root["culling"];
	if (m_culling.m_enabled) {
		node_culling["threshold"] = m_culling.m_threshold;
	}
	// Time Offset
	node_root["timeOffset"] = m_timeOffset;
	// Items
	Json::Value& node_items = node_root["items"];
	for (size_t i = 0; i < m_items.size(); i++)
	{
		Json::Value node_item;
		node_item["sound"] = m_items[i].m_soundPath;
		bool isPitchRange = (m_items[i].m_pitchRange.x != m_items[i].m_pitchRange.y);
		if (isPitchRange) { // pitch range
			Json::Value node_item_pitchRange;
			node_item_pitchRange["min"] = m_items[i].m_pitchRange.x;
			node_item_pitchRange["max"] = m_items[i].m_pitchRange.y;
			node_item["pitch"] = node_item_pitchRange;
		}
		else { // fixed pitch
			node_item["pitch"] = m_items[i].m_pitchRange.x; // x and y are the same
		}
		node_item["volume"] = m_items[i].m_volume;
		node_items.append(node_item);
	}
	std::stringstream stream;
	stream << node_root;
	return stream.str();
}

void SoundEntityDesc::imgui_edit()
{
	// Looping
	ImGui::Checkbox("Looping", &m_looping);
	// Effect
	ImGui::Checkbox("##Effect", &m_effect.m_enabled);
	ImGui::SameLine();
	if (ImGui::TreeNodeEx("Effect")) {
		// Attenuation
		bool bTree_attenuation = ImGui::TreeNode("Attenuation");
		ImGui::SameLine();
		SimpleImGui::HelpMarker("Properties for how sound fades away with distance from listener");
		if (bTree_attenuation) {
			if (ImGui::BeginCombo("Func", AttenuationFunc::AsString(m_effect.m_attenuation.m_func).c_str())) {
				for (size_t i = 0; i < AttenuationFunc::LENGTH; i++)
				{
					bool isSelected = (i == (int)m_effect.m_attenuation.m_func);
					if (ImGui::Selectable(AttenuationFunc::AsString((AttenuationFunc::Enum)i).c_str(), isSelected)) {
						m_effect.m_attenuation.m_func = (AttenuationFunc::Enum)i;
					}
				}
				ImGui::EndCombo();
			}
			switch (m_effect.m_attenuation.m_func)
			{
			case AttenuationFunc::Linear:
				ImGui::Text("Eq: A * x + B");
				ImGui::InputFloat("A", &m_effect.m_attenuation.m_rolloff);
				ImGui::InputFloat("B", &m_effect.m_attenuation.m_offset);
				break;
			case AttenuationFunc::Exponential:
				ImGui::Text("Eq: (1 - rolloff)^(x - offset)");
				ImGui::SliderFloat("rolloff", &m_effect.m_attenuation.m_rolloff, 0, 1);
				ImGui::InputFloat("offset", &m_effect.m_attenuation.m_offset);
				break;
			case AttenuationFunc::NegativeExponential:
				ImGui::Text("Eq: (1 - rolloff)/(x - offset)");
				ImGui::SliderFloat("rolloff", &m_effect.m_attenuation.m_rolloff, 0, 1);
				ImGui::InputFloat("offset", &m_effect.m_attenuation.m_offset);
				break;
			case AttenuationFunc::CustomNegativeExponential:
				ImGui::Text("Eq: (1-x/offset)^rolloff");
				ImGui::InputFloat("rolloff", &m_effect.m_attenuation.m_rolloff);
				ImGui::InputFloat("maxDistance", &m_effect.m_attenuation.m_offset);
				break;
			}
			// Clamp
			ImGui::Checkbox("##Clamp", &m_effect.m_attenuation.m_clamp.m_enabled);
			ImGui::SameLine();
			bool bTree_clamp = ImGui::TreeNodeEx("Clamp");
			ImGui::SameLine();
			SimpleImGui::HelpMarker("Clamps attenuation graph when outside specified edges. See graph preview for visual representation.");
			if (bTree_clamp) {
				ImGui::InputFloat("max", &m_effect.m_attenuation.m_clamp.m_max);
				ImGui::InputFloat("min", &m_effect.m_attenuation.m_clamp.m_min);
				ImGui::InputFloat("maxEnd", &m_effect.m_attenuation.m_clamp.m_maxEnd);
				ImGui::SameLine();
				SimpleImGui::HelpMarker("A distance lesser than this is clamped to specified max");
				ImGui::InputFloat("minStart", &m_effect.m_attenuation.m_clamp.m_minStart);
				ImGui::SameLine();
				SimpleImGui::HelpMarker("A distance greater than this is clamped to specified min");
				ImGui::TreePop();
			}
			// Preview Attenuation Graph
			if (ImGui::TreeNode("Preview Graph")) {
				static ImVector<float> attenuationGraphX;
				static ImVector<float> attenuationGraphY;
				AttenuationModel model;
				model.function = AttenuationFunc::AsMethod(m_effect.m_attenuation.m_func);
				model.rolloff = m_effect.m_attenuation.m_rolloff;
				model.offset = m_effect.m_attenuation.m_offset;
				model.clamp = m_effect.m_attenuation.m_clamp.m_enabled;
				model.clampMax = m_effect.m_attenuation.m_clamp.m_max;
				model.clampMaxEnd = m_effect.m_attenuation.m_clamp.m_maxEnd;
				model.clampMin = m_effect.m_attenuation.m_clamp.m_min;
				model.clampMinStart = m_effect.m_attenuation.m_clamp.m_minStart;
				ImPlot::SetNextPlotLimitsY(-0.1f, 1.1f, ImGuiCond_Always);
				if (ImPlot::BeginPlot("Attenuation", "Distance", "Volume", ImVec2(500, 200))) {
					ImPlotLimits limits = ImPlot::GetPlotLimits();
					ImPlot::PlotLine<float>("VolumeByDistance", attenuationGraphX.Data, attenuationGraphY.Data, attenuationGraphX.size());
					// StartClampFill
					if (m_effect.m_attenuation.m_clamp.m_enabled) {
						ImVec2 RectX((float)limits.X.Min, m_effect.m_attenuation.m_clamp.m_maxEnd);
						ImVec2 RectY((float)limits.Y.Min, (float)limits.Y.Max);
						ImPlot::SetNextFillStyle(ImVec4(1, 1, 1, 0.1f));
						ImPlot::PlotRects("##StartBackground", (float*)&RectX, (float*)&RectY, 2);
					}
					// EndClampFill
					if (m_effect.m_attenuation.m_clamp.m_enabled) {
						ImVec2 RectX((float)limits.X.Max, m_effect.m_attenuation.m_clamp.m_minStart);
						ImVec2 RectY((float)limits.Y.Min, (float)limits.Y.Max);
						ImPlot::SetNextFillStyle(ImVec4(1, 1, 1, 0.1f));
						ImPlot::PlotRects("##EndBackground", (float*)&RectX, (float*)&RectY, 2);
					}
					// StartClamp
					if (m_effect.m_attenuation.m_clamp.m_enabled) {
						double StartClampX = m_effect.m_attenuation.m_clamp.m_maxEnd;
						double StartClampY = m_effect.m_attenuation.m_clamp.m_max;
						if (ImPlot::DragPoint("StartClamp", &StartClampX, &StartClampY)) {
							m_effect.m_attenuation.m_clamp.m_maxEnd = (float)StartClampX;
							m_effect.m_attenuation.m_clamp.m_max = (float)StartClampY;
						}
					}
					// EndClamp
					if (m_effect.m_attenuation.m_clamp.m_enabled) {
						double EndClampX = m_effect.m_attenuation.m_clamp.m_minStart;
						double EndClampY = m_effect.m_attenuation.m_clamp.m_min;
						if (ImPlot::DragPoint("EndClamp", &EndClampX, &EndClampY)) {
							m_effect.m_attenuation.m_clamp.m_minStart = (float)EndClampX;
							m_effect.m_attenuation.m_clamp.m_min = (float)EndClampY;
						}
					}
					{ // Plot within graph limits
						ImPlot::FillRange<float>(attenuationGraphX, 100, (float)limits.X.Min, (float)limits.X.Max);
						attenuationGraphY.resize(attenuationGraphX.size());
						for (int i = 0; i < attenuationGraphX.size(); i++)
							attenuationGraphY[i] = model.calc(attenuationGraphX[i]);
					}
					ImPlot::EndPlot();
				}
				ImGui::TreePop();
			}
			ImGui::TreePop();
		}
		// Muffle
		bool bTree_muffle = ImGui::TreeNode("Muffle");
		ImGui::SameLine();
		SimpleImGui::HelpMarker("Properties for sound traversing through terrain");
		if (bTree_muffle) {
			ImGui::InputFloat("minVolume", &m_effect.m_muffle.m_minVolume);
			ImGui::SameLine();
			SimpleImGui::HelpMarker("Sound volume wont go below this value when traversing through terrain");
			ImGui::InputFloat("minPitch", &m_effect.m_muffle.m_minPitch);
			ImGui::SameLine();
			SimpleImGui::HelpMarker("Sound pitch wont go below this value when traversing through terrain");
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}
	// Culling
	ImGui::Checkbox("##Culling", &m_culling.m_enabled);
	ImGui::SameLine();
	if (ImGui::TreeNode("Culling")) {
		ImGui::InputFloat("Threshold", &m_culling.m_threshold);
		ImGui::SameLine();
		SimpleImGui::HelpMarker("If the volume goes below specified threshold it will not be played");
		ImGui::TreePop();
	}
	// Time Offset
	ImGui::InputFloat("Time Offset", &m_timeOffset);
	// Items
	if (ImGui::BeginChild("Items", ImVec2(0, 300), true)) {
		{ // add and del buttons
			if (ImGui::Button("Add")) {
				m_items.push_back(Item());
			}
			ImGui::SameLine();
			bool anyItemSelected = (m_selected_item != -1);
			ImGuiButtonFlags btnDelFlags = (anyItemSelected ? ImGuiButtonFlags_None : ImGuiButtonFlags_Disabled);
			if (ImGui::ButtonEx("Del", ImVec2(0, 0), btnDelFlags)) {
				ImGui::OpenPopup("DelPopup");
			}
			if (ImGui::BeginPopup("DelPopup")) {
				ImGui::Text("Are you sure you want to delete?");
				if (ImGui::Button("Yes!")) {
					m_items.erase(m_items.begin() + m_selected_item);
					if (m_selected_item >= m_items.size())
						m_selected_item = -1;
					ImGui::CloseCurrentPopup();
				}
				ImGui::SameLine();
				if (ImGui::Button("No!"))
					ImGui::CloseCurrentPopup();
				ImGui::EndPopup();
			}
		}
		ImGui::Separator();
		for (size_t i = 0; i < m_items.size(); i++)
		{

			ImGuiTreeNodeFlags treeFlags = (m_selected_item == i ? ImGuiTreeNodeFlags_Selected : ImGuiTreeNodeFlags_None);
			treeFlags |= ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
			std::string name = (m_items[i].m_soundPath == "" ? "..." : m_items[i].m_soundPath);
			bool bTree_item = ImGui::TreeNodeEx(std::to_string(i).c_str(), treeFlags, "[%i]: %s", i, name.c_str());
			if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
				m_selected_item = (m_selected_item == (int)i ? -1 : (int)i);
			}
			if (bTree_item) {
				ImGui::InputFloat("Volume", &m_items[i].m_volume);
				bool bTree_pitchRange = ImGui::TreeNode("Pitch Range");
				ImGui::SameLine();
				SimpleImGui::HelpMarker("The sound will randomize a value between min and max value each time it is played");
				if (bTree_pitchRange) {
					if (ImGui::InputFloat("Min", &m_items[i].m_pitchRange.x))
						m_items[i].m_pitchRange.x = Clamp<float>(m_items[i].m_pitchRange.x, 0, m_items[i].m_pitchRange.y); // cannot go below zero or above max
					if (ImGui::InputFloat("Max", &m_items[i].m_pitchRange.y))
						m_items[i].m_pitchRange.y = max(m_items[i].m_pitchRange.x, m_items[i].m_pitchRange.y); // cannot go below min
					ImGui::TreePop();
				}
				{ // Edit Sound Path
					static std::vector<std::string> files;
					bool previewUpdated = SimpleImGui::SearchBar("Sound", m_items[i].m_soundPath, files);
					if (previewUpdated || files.size() == 0) {
						SimpleFilesystem::readDirectory("Assets/Sounds", files);
						SimpleFilesystem::cutEnding(files);
					}
				}
				ImGui::TreePop();
			}
		}
		ImGui::EndChild();
	}

}
