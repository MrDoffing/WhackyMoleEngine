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

	AnimationRepository();

public:
	static AnimationRepository* getInstance();

};

