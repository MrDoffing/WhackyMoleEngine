#pragma once
#include "ResourceRepository.h"
#include "FbxLoader.h"
#include "AnimatedModel.h"

#define ANIMATION_PATH "Assets/Models/"

class AnimationRepositoryImplementation : public ResourceRepository
{
private:
	std::mutex m_loadMutex;
	std::shared_ptr<std::thread> m_preloadThread = nullptr;
	bool m_runPreloadThread = true;
	std::vector<std::string> m_meshList;

	void meshPreloader();

private:
	ResourcePtr loadResource(std::string path) override;

public:

	void lock();
	void unlock();
	void preloadMeshes();
	void waitForPreload();
	void abortPreload();

	AnimationRepositoryImplementation();
	~AnimationRepositoryImplementation();
};

