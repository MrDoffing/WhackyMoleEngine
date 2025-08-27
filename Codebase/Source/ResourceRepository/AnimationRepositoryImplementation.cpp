#include "pch.h"
#include "AnimationRepositoryImplementation.h"

AnimationRepositoryImplementation::AnimationRepositoryImplementation() : ResourceRepository("Animation", ANIMATION_PATH) {

}

AnimationRepositoryImplementation::~AnimationRepositoryImplementation()
{
	if (m_preloadThread != nullptr)
		m_preloadThread->detach();
}

void AnimationRepositoryImplementation::meshPreloader()
{
	std::vector<std::string> animationList;

	// Mole
	animationList.push_back("Mole.fbx");

	// Equipment
	animationList.push_back("grapplingHookAnimated.fbx");
	animationList.push_back("grapplingHookGoldAnimated.fbx");
	animationList.push_back("PickaxeAnimated.fbx");
	animationList.push_back("PickaxeGoldAnimated.fbx");

	// Centipede
	animationList.push_back("bughead.fbx");


	for (int i = 0; i < animationList.size() && m_runPreloadThread; i++)
	{
		get(animationList[i], true);
	}
}

ResourcePtr AnimationRepositoryImplementation::loadResource(std::string path)
{
	AnimatedModel* dataPtr = new AnimatedModel();
	lock();
	bool success = dataPtr->load(path);
	unlock();
	if (!success) {
		delete dataPtr;
		dataPtr = nullptr;
	}
	return dataPtr;
}

void AnimationRepositoryImplementation::lock()
{
	m_loadMutex.lock();
}

void AnimationRepositoryImplementation::unlock()
{
	m_loadMutex.unlock();
}

void AnimationRepositoryImplementation::preloadMeshes()
{
	//m_preloadThread = std::make_shared<std::thread>(&AnimationRepositoryImplementation::meshPreloader, this);
	meshPreloader();
}

void AnimationRepositoryImplementation::waitForPreload()
{
	if (m_preloadThread != nullptr)
	{
		m_preloadThread->join();
		m_preloadThread.reset();
	}
}

void AnimationRepositoryImplementation::abortPreload()
{
	m_runPreloadThread = false;
	if (m_preloadThread != nullptr)
	{
		m_preloadThread->join();
		m_preloadThread.reset();
	}
}
