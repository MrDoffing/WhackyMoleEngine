#pragma once
#pragma warning( push )
#pragma warning( disable : 26812 )
#pragma warning( disable : 26495 )
#pragma warning( disable : 26451 )
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include "imgui_stdlib.h"
#include "implot.h"
#include "implot_internal.h"
#pragma warning( pop )

#include "WStringConvertHelper.h"

namespace SimpleImGui {

	inline void HelpMarker(const char* desc)
	{
		ImGui::TextDisabled("(?)");
		if (ImGui::IsItemHovered()) {
			ImGui::BeginTooltip();
			ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
			ImGui::TextUnformatted(desc);
			ImGui::PopTextWrapPos();
			ImGui::EndTooltip();
		}
	}

	template<typename ENUM, int LENGTH>
	inline void ComboSelector(const char* label, ENUM& selectedEnum, std::array<std::string, LENGTH> enumStrings)
	{
		if (ImGui::BeginCombo(label, enumStrings[(size_t)selectedEnum].c_str())) {
			for (size_t i = 0; i < LENGTH; i++)
			{
				bool isSelected = ((size_t)selectedEnum == i);
				if (ImGui::Selectable(enumStrings[i].c_str(), isSelected)) {
					selectedEnum = (ENUM)i;
				}
			}
			ImGui::EndCombo();
		}
	}

	namespace { // hidden from external includes
		inline bool containsSubString(std::string subStr, std::string fullStr, bool caseSensitive = false) {
			if (subStr == "")
				return true;
			if (!caseSensitive) {
				// Use locale-independent conversion to avoid Turkish locale issues
				toLowerInvariant(subStr);
				toLowerInvariant(fullStr);
			}
			int steps = (int)fullStr.length() - (int)subStr.length() + 1;
			for (int i = 0; i < steps; i++)
			{
				std::string sub = fullStr.substr(i, subStr.length());
				if (sub == subStr) {
					return true;
				}
			}
			return false;
		}
	}
	/*
	* Input field with popup selection search bar.
	* Filters option by preview input.
	* Return true if preview was updated.
	*/
	inline bool SearchBar(const char* label, std::string& preview, const std::vector<std::string>& options, bool caseSensitive = false) {
		/*
		* Implemention of search bar is a bit strange due to some issues.
		* 1. Popup shall only be visible when input field is active but popup easily takes the focus.
		* Solution: force window to not take focus but always stay in front of everything else.
		* 2. Selecting in the popup takes focus from the input field and doesnt register the selection.
		* Solution: The hovered selection is stored and used when the mouse clicks (requires persistent memory).
		*/
		bool previewUpdated = false;
		previewUpdated |= ImGui::InputText(label, &preview); // is search bar
		bool isSearchBarActive = ImGui::IsItemActive();

		ImGuiID id = ImGui::GetItemID();
		static std::list<std::pair<ImGuiID, std::string>> s_hoveredSelections; // handles unique data for each instance
		std::pair<ImGuiID, std::string>* hoveredSelection = nullptr;
		// find current data
		for (auto& i : s_hoveredSelections)
		{
			if (id == i.first) {
				hoveredSelection = &i;
				break;
			}
		}
		// Handle select action
		if (hoveredSelection && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
			preview = hoveredSelection->second; // select hovered selection
			previewUpdated = true;
		}
		// Search bar popup
		bool anyHovered = false;
		if (isSearchBarActive) { // only show popup when writing field is active
			ImGuiWindowFlags winFlags = 0;
			winFlags |= ImGuiWindowFlags_NoMove;
			winFlags |= ImGuiWindowFlags_NoResize;
			winFlags |= ImGuiWindowFlags_NoFocusOnAppearing; // dont take focus from previous window
			winFlags |= ImGuiWindowFlags_NoTitleBar; // only show content
			ImVec2 itemPos = ImGui::GetCursorPos() + ImGui::GetWindowPos();
			ImGui::SetNextWindowPos(itemPos);
			ImVec2 itemSize = ImGui::GetItemRectSize();
			ImGui::SetNextWindowSize(ImVec2(itemSize.x, 300));
			if (ImGui::Begin("SearchPopup", nullptr, winFlags)) {
				ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow()); // force popup to be at front (but not focus)
				std::vector<std::string> filteredOptions;
				filteredOptions.reserve(options.size());
				// filter files
				for (size_t i = 0; i < options.size(); i++)
				{
					if (containsSubString(preview, options[i], caseSensitive)) {
						filteredOptions.push_back(options[i]);
					}
				}
				// imgui list
				for (size_t i = 0; i < filteredOptions.size(); i++)
				{
					bool isSelected = (filteredOptions[i] == preview);
					ImGui::Selectable(filteredOptions[i].c_str(), isSelected); // note: selection cant be clicked due to issues
					if (ImGui::IsItemHovered()) {
						if (hoveredSelection == nullptr)
							s_hoveredSelections.push_back(std::pair<ImGuiID, std::string>(id, filteredOptions[i]));
						else
							hoveredSelection->second = filteredOptions[i];
						anyHovered = true;
					}
				}
			}
			ImGui::End();
		}
		if (!anyHovered && hoveredSelection) {
			// remove hovered selection
			for (auto i = s_hoveredSelections.begin(); i != s_hoveredSelections.end(); i++)
			{
				if (id == (*i).first) {
					s_hoveredSelections.erase(i);
					break;
				}
			}
		}
		return previewUpdated;
	}
}