#include "pch.h"
#include "TextureRepository.h"
#include "TextureRepositoryImplementation.h"

namespace TextureRepository 
{
	TextureRepositoryImplementation g_repository;
	Repository<Texture> g_repository_wrapper = Repository<Texture>(&g_repository);

	Repository<Texture>* TextureRepository::getInstance()
	{
		return &g_repository_wrapper;
	}
}