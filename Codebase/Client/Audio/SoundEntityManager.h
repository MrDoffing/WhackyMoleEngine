#pragma once
#include "SoundEntity.h"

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

class SoundEntityManager {
private:
	static SoundEntityManager m_this;

	std::list<SoundEntity*> m_entityRefs;

public:
	static SoundEntityManager& getInstance();

	static void update(double dt);

	static void addRef(SoundEntity* ref);
	static void delRef(SoundEntity* ref);

	void imgui_soundEntityEditor();

};