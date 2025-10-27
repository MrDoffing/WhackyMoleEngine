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
	// Mole
	m_meshList.push_back("Mole.fbx");
	m_meshList.push_back("mole_eyes_normal_r.fbx");
	m_meshList.push_back("mole_hat_mining.fbx");
	m_meshList.push_back("mole_eyes_normal_l.fbx");

	// Equipment
	m_meshList.push_back("grapplingHookAnimated.fbx");
	m_meshList.push_back("PickaxeAnimated.fbx");
	m_meshList.push_back("pickaxe.fbx");
	m_meshList.push_back("bomb.fbx");
	m_meshList.push_back("firework.fbx");
	m_meshList.push_back("shovel.fbx");
	m_meshList.push_back("pickaxeanimated2.fbx");

	m_meshList.push_back("treasurepile.fbx");

	// Centipede
	m_meshList.push_back("bughead.fbx");


	for (int i = 0; i < m_meshList.size() && m_runPreloadThread; i++)
	{
		get(m_meshList[i], true);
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
	else
	{
		bool done = false;
		while (!done)
		{
			done = true;
			for (int i = 0; i < m_meshList.size(); i++)
			{
				if (!get(m_meshList[i])->isLoaded())
					done = false;
			}
		}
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
