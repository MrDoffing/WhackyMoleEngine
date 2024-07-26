#pragma once
#include "SoundEntity.h"

#include "TextureRepository.h"

class SoundEntityManager {
private:
	static SoundEntityManager m_this;

	std::list<SoundEntity*> m_entityRefs;

	bool m_tex_init = false;
	Resource<Texture> m_tex;

	SoundEntity m_soundEntity_tester;
	struct SEDEditor {
		std::string soundEntityName;
		SoundEntityDesc description;
		SoundEntity tester;
		SEDEditor(std::string name) {
			soundEntityName = name;
			description.read(SoundEntityManager::asFullPath(name));
			tester.setSound(name);
		}
	};
	std::vector<SEDEditor> m_sedEditors;

private:
	static std::string asFullPath(std::string sedName);
	std::string findDuplicationName(std::string filename) const;

	void updateSEDEditor(SEDEditor& editor, bool& requestClose);

public:
	static SoundEntityManager& getInstance();

	static void update(double dt);

	static void addRef(SoundEntity* ref);
	static void delRef(SoundEntity* ref);

	void imgui_soundEntityEditor();

};