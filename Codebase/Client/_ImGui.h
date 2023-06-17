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

namespace SimpleImGui {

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
}