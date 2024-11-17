#pragma once
#include "RepositoryInterfaces.h"
#include "ShaderRepositoryResources.h"

namespace VertexShaderRepository {
	Repository<VertexShaderResource>* getInstance();
}

namespace GeometryShaderRepository {
	Repository<GeometryShaderResource>* getInstance();
}

namespace PixelShaderRepository {
	Repository<PixelShaderResource>* getInstance();
}