#include "pch.h"
#include "AudioRepository.h"
#include "AudioRepositoryImplementation.h"

namespace AudioRepository
{
	AudioRepositoryImplementation g_repository;
	Repository<AudioBuffer> g_repository_wrapper = Repository<AudioBuffer>(&g_repository);

	Repository<AudioBuffer>* AudioRepository::getInstance()
	{
		return &g_repository_wrapper;
	}
}

