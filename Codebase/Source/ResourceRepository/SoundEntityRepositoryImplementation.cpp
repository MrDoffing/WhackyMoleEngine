#include "pch.h"
#include "SoundEntityRepositoryImplementation.h"
#include "SoundEntityDesc.h"

ResourcePtr SoundEntityRepositoryImplementation::loadResource(std::string path)
{
	SoundEntityDesc* desc = new SoundEntityDesc();
	bool success = desc->read(path);
	if (!success) {
		delete desc;
		desc = nullptr;
	}
	return desc;
}

SoundEntityRepositoryImplementation::SoundEntityRepositoryImplementation()
	: ResourceRepository("Sound Entity", SOUND_ENTITY_PATH)
{
}

SoundEntityRepositoryImplementation::~SoundEntityRepositoryImplementation()
{
}
