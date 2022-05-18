#include "pch.h"
#include "SoundLab.h"
#include "filesystemhelper.h"

void SoundLab::loadSoundList()
{
	m_soundNames.clear();
	// load sound names from folder. 

	std::vector<std::string> files;
	SimpleFilesystem::readDirectory("Assets/Sounds", files);	// get all file names in folder
	for (std::string file : files)
	{
		size_t pos = file.find(".wav");
		if (pos != std::string::npos)
		{
			m_soundNames.push_back(file.substr(0, pos));	// extract the texture name
		}
	}
}

void SoundLab::copyToClipboard(const std::string& s)
{
	OpenClipboard(0);
	EmptyClipboard();
	HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, s.size());
	if (!hg) {
		CloseClipboard();
		return;
	}
	LPVOID lock = GlobalLock(hg);
	if (lock != NULL)
		memcpy(lock, s.c_str(), s.size());
	GlobalUnlock(hg);
	SetClipboardData(CF_TEXT, hg);
	CloseClipboard();
	GlobalFree(hg);
}

std::string SoundLab::prepareForCopy(std::vector<SoundInstance>& sounds)
{
	std::string str = "";
	for (SoundInstance& sound : sounds)
	{
		str.append(sound.toString());
	}
	return str;
}

SoundLab::SoundLab()
{
	loadSoundList();
}

void SoundLab::imGuiProperties(double dt)
{
	//auto findInVector = [](std::string str, std::vector<std::string>& soundNames)
	//{
	//	for (int i = 0; i < soundNames.size(); ++i)
	//	{
	//		if (str  == soundNames[i])
	//		{
	//			return i;
	//		}
	//	}
	//	return 0;
	//};
	auto vectorGetter = [](void* data, int n, const char** out_text)	// needed to use ImGui::ListBox with vector labels
	{
		const std::vector<std::string>* v = (std::vector<std::string>*)data;
		*out_text = v->at(n).c_str();
		return true;
	};


	// load sounds from folder
	if (ImGui::Button("Reload Sounds"))
	{
		loadSoundList();
	}

	// add button
	if (ImGui::Button("Add instance"))
	{
		m_sounds.push_back(SoundInstance());
	}

	// change settings
	for (int i = 0; i < m_sounds.size(); ++i)
	{
		ImGui::PushID(i);

		// textlist		
		//int index = findInVector(m_sounds[i].soundName, m_soundNames);
		int index = 0;
		if (m_sounds[i].openList)
		{
			if (ImGui::ListBox("", &index, vectorGetter, (void*)&m_soundNames, (int)m_soundNames.size(), 7))
			{
				m_sounds[i].soundName = m_soundNames[index];
				m_sounds[i].openList = false;
			}

		}
		else // close list, show only selected
		{
			std::vector<std::string> temp{ m_sounds[i].soundName };
			if (ImGui::ListBox("", &index, vectorGetter, (void*)&temp, 1, 1))
			{
				// close others
				for (auto& sound : m_sounds)
					sound.openList = false;

				m_sounds[i].openList = true;
			}
		}

		ImGui::SameLine();
		m_sounds[i].settingsOnImGui(i);
		ImGui::SameLine();
		if (ImGui::Button("Remove"))
		{
			m_sounds.erase(m_sounds.begin() + i);
		}
		ImGui::PopID();
	}

	// play sounds
	if (ImGui::Button("Play sound"))
	{
		for (int i = 0; i < m_sounds.size(); ++i)
		{
			std::thread t([](SoundInstance sound) {sound.play(); }, m_sounds[i]);
			t.detach();
		}
	}
	ImGui::SameLine();
	if (ImGui::Checkbox("Play loop", &m_playLoop))
	{
		m_timer = m_loopRepeat;
	}
	if (m_playLoop)
	{
		m_timer += dt;
		if (m_timer > m_loopRepeat)
		{
			m_timer -= m_loopRepeat;
			for (int i = 0; i < m_sounds.size(); ++i)
			{
				std::thread t([](SoundInstance sound) {sound.play(); }, m_sounds[i]);
				t.detach();
			}
		}
	}

	// copy to clipboard
	if (ImGui::Button("CopyToClipboard"))
	{
		std::string copy = prepareForCopy(m_sounds);
		copyToClipboard(copy);
	}
	ImGui::SameLine();
	ImGui::Text(" (doesn't export delay)");
}