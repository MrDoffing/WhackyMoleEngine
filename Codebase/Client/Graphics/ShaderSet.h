#pragma once
#include "SimpleDirectX.h"
#include "ResourceRepository.h"

#define SHADERPATH_HLSL "Source/Shaders/hlsl/"
#define SHADERPATH_CSO "Source/Shaders/cso/"
#define INSERT_SHADERPATH_HLSL(name) (SHADERPATH_HLSL + name + ".hlsl")
#define INSERT_SHADERPATH_CSO(name) (SHADERPATH_CSO + name + ".cso")

struct VertexShaderResource : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3DBlob> m_blob; // used when creating input layout
	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
	bool _read(std::string path) override {
		enum ShaderFile {NONE, CSO, HLSL} shaderToLoad = NONE;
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
		if (shaderToLoad == CSO)
			return SUCCEEDED(CreateVertexShader_CSO(m_vertexShader, csoPath, m_blob));
		else if (shaderToLoad == HLSL)
			return SUCCEEDED(CreateVertexShader(m_vertexShader, hlslPath, "main", m_blob));
		else
			return false;
	}
	time_t readAgeOfFile(std::string path) const override {
		std::string hlslPath = INSERT_SHADERPATH_HLSL(path);
		std::string csoPath = INSERT_SHADERPATH_CSO(path);
		struct stat desc;
		time_t hlslAge = (SimpleFilesystem::getFileDesc(hlslPath, desc) ? desc.st_mtime : time_t(0));
		time_t csoAge = (SimpleFilesystem::getFileDesc(csoPath, desc) ? desc.st_mtime : time_t(0));
		return max(hlslAge, csoAge);
	}
};

struct GeometryShaderResource : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_geometryShader;
	bool _read(std::string path) override {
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
		if (shaderToLoad == CSO)
			return SUCCEEDED(CreateGeometryShader_CSO(m_geometryShader, csoPath));
		else if (shaderToLoad == HLSL)
			return SUCCEEDED(CreateGeometryShader(m_geometryShader, hlslPath, "main"));
		else
			return false;
	}
	time_t readAgeOfFile(std::string path) const override {
		std::string hlslPath = INSERT_SHADERPATH_HLSL(path);
		std::string csoPath = INSERT_SHADERPATH_CSO(path);
		struct stat desc;
		time_t hlslAge = (SimpleFilesystem::getFileDesc(hlslPath, desc) ? desc.st_mtime : time_t(0));
		time_t csoAge = (SimpleFilesystem::getFileDesc(csoPath, desc) ? desc.st_mtime : time_t(0));
		return max(hlslAge, csoAge);
	}
};

struct PixelShaderResource : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
	bool _read(std::string path) override {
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
		if (shaderToLoad == CSO)
			return SUCCEEDED(CreateFragmentShader_CSO(m_pixelShader, csoPath));
		else if (shaderToLoad == HLSL)
			return SUCCEEDED(CreateFragmentShader(m_pixelShader, hlslPath, "main"));
		else
			return false;
	}
	time_t readAgeOfFile(std::string path) const override {
		std::string hlslPath = INSERT_SHADERPATH_HLSL(path);
		std::string csoPath = INSERT_SHADERPATH_CSO(path);
		struct stat desc;
		time_t hlslAge = (SimpleFilesystem::getFileDesc(hlslPath, desc) ? desc.st_mtime : time_t(0));
		time_t csoAge = (SimpleFilesystem::getFileDesc(csoPath, desc) ? desc.st_mtime : time_t(0));
		return max(hlslAge, csoAge);
	}
};

/*
Manages shader resources.
*/
class ShaderSet
{
protected:
	bool m_loaded = false; // has all resources succesfully been created
	std::vector<D3D11_INPUT_ELEMENT_DESC> m_inputDescriptions; // vertex input description used for creating the input layout
	Microsoft::WRL::ComPtr<ID3D11InputLayout> m_vertexLayout;
	time_t m_layoutTime = 0; // latest load time (used to compare age against vertex resource and recreate it if old)

	// Global shader respositories
	static ResourceRepository<VertexShaderResource> m_repository_vertexShaders;
	static ResourceRepository<GeometryShaderResource> m_repository_geometryShaders;
	static ResourceRepository<PixelShaderResource> m_repository_pixelShaders;

	// Shader resource references
	std::shared_ptr<VertexShaderResource> m_vertexReference;
	std::shared_ptr<GeometryShaderResource> m_geometryReference;
	std::shared_ptr<PixelShaderResource> m_pixelReference;

private:
	std::shared_ptr<VertexShaderResource> getVertexResource(std::string shaderName);
	std::shared_ptr<GeometryShaderResource> getGeometryResource(std::string shaderName);
	std::shared_ptr<PixelShaderResource> getPixelResource(std::string shaderName);

	bool createInputLayout(std::vector<D3D11_INPUT_ELEMENT_DESC>& descriptions, std::shared_ptr<VertexShaderResource>& vertexReference);

public:
	Microsoft::WRL::ComPtr<ID3D11InputLayout> getInputLayout();
	Microsoft::WRL::ComPtr<ID3D11VertexShader> getVertexShader();
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> getGeometryShader();
	Microsoft::WRL::ComPtr<ID3D11PixelShader> getPixelShader();
	bool isLoaded() const;
	bool createShaders(std::string vertexName, std::string geometryName, std::string fragmentName,
		D3D11_INPUT_ELEMENT_DESC* inputDesc = nullptr, int inputDescCount = 0);

	/* Binds shader resources to pipeline */
	void bindShadersAndLayout();
	/* Clears all pipeline shader bindings */
	static void clearShaderBindings();

	/* Update resources if any shader resource has reloaded */
	bool updateResources(double dt);
	/* Updates global shader repositories. Shader resources reloads if updated */
	static bool updateRepositories(double dt);

};