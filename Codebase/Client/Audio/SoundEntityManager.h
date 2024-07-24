#pragma once
#include "SoundEntity.h"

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