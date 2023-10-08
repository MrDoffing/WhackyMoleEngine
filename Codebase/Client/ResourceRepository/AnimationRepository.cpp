#include "pch.h"
#include "AnimationRepository.h"

AnimationRepository AnimationRepository::m_this;

AnimationRepository::AnimationRepository() : ResourceRepository<AnimationResource>("Animation", ANIMATION_PATH) {

}

AnimationRepository::~AnimationRepository()
{
	if (m_preloadThread != nullptr)
		m_preloadThread->detach();
}

void AnimationRepository::meshPreloader()
{
	std::vector<std::string> animationList;

	// Equipment
	animationList.push_back("grapplingHookAnimated.fbx");
	animationList.push_back("grapplingHookGoldAnimated.fbx");
	animationList.push_back("PickaxeAnimated.fbx");
	animationList.push_back("PickaxeGoldAnimated.fbx");

	// Mole
	animationList.push_back("Mole.fbx");

	// Centipede
	animationList.push_back("bughead.fbx");


	for (int i = 0; i < animationList.size() && m_runPreloadThread; i++)
	{
		AnimationRepository::getInstance()->get(animationList[i]);
	}
}

AnimationRepository* AnimationRepository::getInstance()
{
	return &m_this;
}

void AnimationRepository::lock()
{
	m_loadMutex.lock();
}

void AnimationRepository::unlock()
{
	m_loadMutex.unlock();
}

void AnimationRepository::preloadMeshes()
{
	m_preloadThread = std::make_shared<std::thread>(&AnimationRepository::meshPreloader, this);
}

void AnimationRepository::waitForPreload()
{
	if (m_preloadThread != nullptr)
	{
		m_preloadThread->join();
		m_preloadThread.reset();
	}
}

void AnimationRepository::abortPreload()
{
	m_runPreloadThread = false;
	if (m_preloadThread != nullptr)
	{
		m_preloadThread->join();
		m_preloadThread.reset();
	}
}

bool AnimationResource::_read(std::string path)
{
	AnimationRepository::getInstance()->lock();
	bool success = animation->load(path);
	AnimationRepository::getInstance()->unlock();
	return success;
}
