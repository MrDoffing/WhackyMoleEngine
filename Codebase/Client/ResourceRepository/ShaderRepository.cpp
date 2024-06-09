#include "pch.h"
#include "ShaderRepository.h"
#include "ShaderRepositoryImplementation.h"

namespace VertexShaderRepository
{
	VertexShaderRepositoryImplementation g_repository;
	Repository<VertexShaderResource> g_repository_wrapper = Repository<VertexShaderResource>(&g_repository);
	Repository<VertexShaderResource>* getInstance()
	{
		return &g_repository_wrapper;
	}
}

namespace GeometryShaderRepository
{
	GeometryShaderRepositoryImplementation g_repository;
	Repository<GeometryShaderResource> g_repository_wrapper = Repository<GeometryShaderResource>(&g_repository);
	Repository<GeometryShaderResource>* getInstance()
	{
		return &g_repository_wrapper;
	}
}

namespace PixelShaderRepository
{
	PixelShaderRepositoryImplementation g_repository;
	Repository<PixelShaderResource> g_repository_wrapper = Repository<PixelShaderResource>(&g_repository);
	Repository<PixelShaderResource>* getInstance()
	{
		return &g_repository_wrapper;
	}
}