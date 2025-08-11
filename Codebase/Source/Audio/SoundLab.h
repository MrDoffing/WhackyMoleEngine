#pragma once
#include "AudioController.h"

class SoundLab
{
private:
	struct SoundInstance
	{
		std::string soundName = "mineral_pickup_1";
		float volume = 1.f;
		float pitch = 1.f;
		int delay = 0;
		bool openList = false;
		bool mute = false;
		void settingsOnImGui(int index)
		{
			ImGui::SliderFloat("Volume", &volume, 0, 2);
			ImGui::SameLine();
			ImGui::SliderFloat("Pitch", &pitch, 0, 2);
			ImGui::SameLine();
			ImGui::SliderInt("Delay", &delay, 0, 1000);
			ImGui::SameLine();
			ImGui::Checkbox("Mute", &mute);
		}
		void play()
		{
			if (mute)
				return;
			std::this_thread::sleep_for(std::chrono::milliseconds(delay)); AudioController::getInstance()->quickPlay(soundName, volume, pitch);
		}
		std::string toString() const
		{
			if (!mute)
				return "AudioController::getInstance()->quickPlay(\"" + soundName + "\""
				", " + std::to_string(volume) + "f, " + std::to_string(pitch) + "f);\n";
			else
				return "";
		}
	};

	std::vector<std::string> m_soundNames;
	std::vector<SoundInstance> m_sounds{ SoundInstance() };
	bool m_playLoop = false;
	double m_timer = 0;
	double m_loopRepeat = 1.0;


	void loadSoundList();
	static void copyToClipboard(const std::string& s);
	std::string prepareForCopy(std::vector<SoundInstance>& sounds);


public:
	SoundLab();
	void imGuiProperties(double dt);

};

