#pragma once
#include "ResourceRepository.h"

#define SOUND_ENTITY_PATH "Assets/SoundEntities/"

/*
Singelton class.
Manages shared sound entity resources.
*/
class SoundEntityRepositoryImplementation : public ResourceRepository
{
public:
	ResourcePtr loadResource(std::string path) override;

	SoundEntityRepositoryImplementation();
	~SoundEntityRepositoryImplementation();
};