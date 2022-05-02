#include "pch.h"
#include "AnimationRepository.h"

AnimationRepository AnimationRepository::m_this;

AnimationRepository::AnimationRepository() : ResourceRepository<AnimationResource>("Animation", ANIMATION_PATH) {

}

AnimationRepository* AnimationRepository::getInstance()
{
	return &m_this;
}

bool AnimationResource::_read(std::string path)
{
	return animation->load(path);
}
