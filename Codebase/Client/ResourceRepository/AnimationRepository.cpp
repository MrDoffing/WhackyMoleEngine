#include "pch.h"
#include "AnimationRepository.h"
#include "AnimationRepositoryImplementation.h"

namespace AnimationRepository
{
	AnimationRepositoryImplementation g_repository;
	Repository<AnimatedModel> g_repository_wrapper = Repository<AnimatedModel>(&g_repository);
	Repository<AnimatedModel>* getInstance()
	{
		return &g_repository_wrapper;
	}

	void preloadMeshes()
	{
		//g_repository.preloadMeshes(); // DEBUG. Readd when done debugging
	}

	void waitForPreload()
	{
		g_repository.waitForPreload();
	}

	void abortPreload()
	{
		g_repository.abortPreload();
	}
}