#pragma once
#include "ResourceRepository.h"
#include "SimpleDirectX.h"
#include "ShaderRepositoryResources.h"

#define SHADERPATH_HLSL "Source/Shaders/hlsl/"
#define SHADERPATH_CSO "Source/Shaders/cso/"
#define INSERT_SHADERPATH_HLSL(name) (SHADERPATH_HLSL + name + ".hlsl")
#define INSERT_SHADERPATH_CSO(name) (SHADERPATH_CSO + name + ".cso")

inline time_t readAgeOfShader(std::string path) {
	std::string hlslPath = INSERT_SHADERPATH_HLSL(path);
	std::string csoPath = INSERT_SHADERPATH_CSO(path);
	struct stat desc;
	time_t hlslAge = (SimpleFilesystem::getFileDesc(hlslPath, desc) ? desc.st_mtime : time_t(0));
	time_t csoAge = (SimpleFilesystem::getFileDesc(csoPath, desc) ? desc.st_mtime : time_t(0));
	return max(hlslAge, csoAge);
}

class VertexShaderRepositoryImplementation : public ResourceRepository
{
private:
	ResourcePtr loadResource(std::string path) override {
		VertexShaderResource* dataPtr = new VertexShaderResource();
		VertexShaderResource& data = *dataPtr;
		enum ShaderFile { NONE, CSO, HLSL } shaderToLoad = NONE;
		std::string hlslPath = INSERT_SHADERPATH_HLSL(path);
		std::string csoPath = INSERT_SHADERPATH_CSO(path);
		struct stat desc;
		time_t hlslAge = (SimpleFilesystem::getFileDesc(hlslPath, desc) ? desc.st_mtime : time_t(0));
		time_t csoAge = (SimpleFilesystem::getFileDesc(csoPath, desc) ? desc.st_mtime : time_t(0));
		// Determine shader file to read
		if (csoAge == 0 && hlslAge == 0)
			shaderToLoad = NONE; // shaders doesnt exist
		else if (csoAge == 0)
			shaderToLoad = HLSL; // cso doesnt exist, read hlsl
		else if (hlslAge == 0)
			shaderToLoad = CSO; // hlsl doesnt exist, read cso
		else
			shaderToLoad = (csoAge > hlslAge ? CSO : HLSL); // read oldest shader file
		// Read shader
		bool success;
		if (shaderToLoad == CSO)
			success = SUCCEEDED(CreateVertexShader_CSO(data.m_vertexShader, csoPath, data.m_blob));
		else if (shaderToLoad == HLSL)
			success = SUCCEEDED(CreateVertexShader(data.m_vertexShader, hlslPath, "main", data.m_blob));
		else
			success = false;
		if (!success) {
			delete dataPtr;
			dataPtr = nullptr;
		}
		return dataPtr;
	}
	time_t readAgeOfFile(std::string path) const override {
		return readAgeOfShader(path);
	}
public:
	VertexShaderRepositoryImplementation() : ResourceRepository("Vertex Shader") {}
};

class GeometryShaderRepositoryImplementation : public ResourceRepository
{
private:
	ResourcePtr loadResource(std::string path) override {
		GeometryShaderResource* dataPtr = new GeometryShaderResource();
		GeometryShaderResource& data = *dataPtr;
		enum ShaderFile { NONE, CSO, HLSL } shaderToLoad = NONE;
		std::string hlslPath = INSERT_SHADERPATH_HLSL(path);
		std::string csoPath = INSERT_SHADERPATH_CSO(path);
		struct stat desc;
		time_t hlslAge = (SimpleFilesystem::getFileDesc(hlslPath, desc) ? desc.st_mtime : time_t(0));
		time_t csoAge = (SimpleFilesystem::getFileDesc(csoPath, desc) ? desc.st_mtime : time_t(0));
		// Determine shader file to read
		if (csoAge == 0 && hlslAge == 0)
			shaderToLoad = NONE; // shaders doesnt exist
		else if (csoAge == 0)
			shaderToLoad = HLSL; // cso doesnt exist, read hlsl
		else if (hlslAge == 0)
			shaderToLoad = CSO; // hlsl doesnt exist, read cso
		else
			shaderToLoad = (csoAge > hlslAge ? CSO : HLSL); // read oldest shader file
		// Read shader
		bool success;
		if (shaderToLoad == CSO)
			success = SUCCEEDED(CreateGeometryShader_CSO(data.m_geometryShader, csoPath));
		else if (shaderToLoad == HLSL)
			success = SUCCEEDED(CreateGeometryShader(data.m_geometryShader, hlslPath, "main"));
		else
			success = false;
		if (!success) {
			delete dataPtr;
			dataPtr = nullptr;
		}
		return dataPtr;
	}
	time_t readAgeOfFile(std::string path) const override {
		return readAgeOfShader(path);
	}
public:
	GeometryShaderRepositoryImplementation() : ResourceRepository("Geometry Shader") {}
};

class PixelShaderRepositoryImplementation : public ResourceRepository
{
private:
	ResourcePtr loadResource(std::string path) override {
		PixelShaderResource* dataPtr = new PixelShaderResource();
		PixelShaderResource& data = *dataPtr;
		enum ShaderFile { NONE, CSO, HLSL } shaderToLoad = NONE;
		std::string hlslPath = INSERT_SHADERPATH_HLSL(path);
		std::string csoPath = INSERT_SHADERPATH_CSO(path);
		struct stat desc;
		time_t hlslAge = (SimpleFilesystem::getFileDesc(hlslPath, desc) ? desc.st_mtime : time_t(0));
		time_t csoAge = (SimpleFilesystem::getFileDesc(csoPath, desc) ? desc.st_mtime : time_t(0));
		// Determine shader file to read
		if (csoAge == 0 && hlslAge == 0)
			shaderToLoad = NONE; // shaders doesnt exist
		else if (csoAge == 0)
			shaderToLoad = HLSL; // cso doesnt exist, read hlsl
		else if (hlslAge == 0)
			shaderToLoad = CSO; // hlsl doesnt exist, read cso
		else
			shaderToLoad = (csoAge > hlslAge ? CSO : HLSL); // read oldest shader file
		// Read shader
		bool success;
		if (shaderToLoad == CSO)
			success = SUCCEEDED(CreateFragmentShader_CSO(data.m_pixelShader, csoPath));
		else if (shaderToLoad == HLSL)
			success = SUCCEEDED(CreateFragmentShader(data.m_pixelShader, hlslPath, "main"));
		else
			success = false;
		if (!success) {
			delete dataPtr;
			dataPtr = nullptr;
		}
		return dataPtr;
	}
	time_t readAgeOfFile(std::string path) const override {
		return readAgeOfShader(path);
	}
public:
	PixelShaderRepositoryImplementation() : ResourceRepository("Pixel Shader") {}
};