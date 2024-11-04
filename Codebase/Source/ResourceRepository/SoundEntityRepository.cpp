#include "pch.h"
#include "SoundEntityRepository.h"
#include "SoundEntityRepositoryImplementation.h"

namespace SoundEntityRepository 
{
	SoundEntityRepositoryImplementation g_repository;
	Repository<SoundEntityDesc> g_repository_wrapper = Repository<SoundEntityDesc>(&g_repository);
	Repository<SoundEntityDesc>* getInstance()
	{
		return &g_repository_wrapper;
	}
}