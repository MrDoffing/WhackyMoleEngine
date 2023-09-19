#pragma once
#include "ResourceRepository.h"
#include "FbxLoader.h"
#include "AnimatedModel.h"

#define ANIMATION_PATH "Assets/Models/"

class AnimationResource : public LoadableResource
{
public:
	std::shared_ptr<AnimatedModel> animation = std::make_shared<AnimatedModel>();

	bool _read(std::string path) override;
};

class AnimationRepository : public ResourceRepository<AnimationResource>
{
private:
	static AnimationRepository m_this;

	std::mutex m_loadMutex;
	std::shared_ptr<std::thread> m_preloadThread = nullptr;
	bool m_runPreloadThread = true;

	AnimationRepository();
	~AnimationRepository();

	void meshPreloader();

public:
	static AnimationRepository* getInstance();

	void lock();
	void unlock();
	void preloadMeshes();
	void waitForPreload();
	void abortPreload();

};

