#pragma once
#include "SimpleDirectX.h"
#include "ResourceRepository.h"

#define READCSO false // reads hlsl otherwise
#define SHADERPATH_HLSL "Source/Shaders/hlsl/"
#define SHADERPATH_CSO "Source/Shaders/cso/"
#define APPENDENDING_HLSL(text) (text + ".hlsl")
#define APPENDENDING_CSO(text) (text + ".cso")

struct VertexShaderResource : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3DBlob> m_blob; // used when creating input layout
	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
	virtual bool _read(std::string path) override = 0;
};
struct VertexLoaderHLSL : public VertexShaderResource {
	bool _read(std::string path) override 
	{
		return SUCCEEDED(CreateVertexShader(m_vertexShader, path, "main", m_blob));
	}
};
struct VertexLoaderCSO : public VertexShaderResource {
	bool _read(std::string path) override 
	{
		return SUCCEEDED(CreateVertexShader_CSO(m_vertexShader, path, m_blob));
	}
};

struct GeometryShaderResource : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_geometryShader;
};
struct GeometryLoaderHLSL : public GeometryShaderResource {
	bool _read(std::string path) override 
	{
		return SUCCEEDED(CreateGeometryShader(m_geometryShader, path, "main"));
	}
};
struct GeometryLoaderCSO : public GeometryShaderResource {
	bool _read(std::string path) override 
	{
		return SUCCEEDED(CreateGeometryShader_CSO(m_geometryShader, path));
	}
};

struct PixelShaderResource : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
};
struct PixelLoaderHLSL : public PixelShaderResource {
	bool _read(std::string path) override 
	{
		return SUCCEEDED(CreateFragmentShader(m_pixelShader, path, "main"));
	}
};
struct PixelLoaderCSO : public PixelShaderResource {
	bool _read(std::string path) override 
	{
		return SUCCEEDED(CreateFragmentShader_CSO(m_pixelShader, path));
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

	// Global HLSL shader respositories
	static ResourceRepository<VertexLoaderHLSL> m_repository_vertexShaders_hlsl;
	static ResourceRepository<GeometryLoaderHLSL> m_repository_geometryShaders_hlsl;
	static ResourceRepository<PixelLoaderHLSL> m_repository_pixelShaders_hlsl;

	// Global CSO shader repositories
	static ResourceRepository<VertexLoaderCSO> m_repository_vertexShaders_cso;
	static ResourceRepository<GeometryLoaderCSO> m_repository_geometryShaders_cso;
	static ResourceRepository<PixelLoaderCSO> m_repository_pixelShaders_cso;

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