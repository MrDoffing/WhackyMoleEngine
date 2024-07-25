#pragma once
#include "SoundEntity.h"

#include "TextureRepository.h"

class SoundEntityManager {
private:
	static SoundEntityManager m_this;

	std::list<SoundEntity*> m_entityRefs;

	bool m_tex_init = false;
	Resource<Texture> m_tex;

private:
	std::string asFullPath(std::string sedName) const;
	std::string findDuplicationName(std::string filename) const;

public:
	static SoundEntityManager& getInstance();

	static void update(double dt);

	static void addRef(SoundEntity* ref);
	static void delRef(SoundEntity* ref);

	void imgui_soundEntityEditor();

};