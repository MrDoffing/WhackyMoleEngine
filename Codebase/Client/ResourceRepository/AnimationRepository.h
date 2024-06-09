#pragma once
#include "RepositoryInterfaces.h"
#include "AnimatedModel.h"

namespace AnimationRepository {
	Repository<AnimatedModel>* getInstance();
	void preloadMeshes();
	void waitForPreload();
	void abortPreload();
}