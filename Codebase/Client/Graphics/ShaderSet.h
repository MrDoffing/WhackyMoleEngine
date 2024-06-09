#pragma once
#include "SimpleDirectX.h"
#include "ShaderRepository.h"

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

	// Shader resource references
	Resource<VertexShaderResource> m_vertexReference;
	Resource<GeometryShaderResource> m_geometryReference;
	Resource<PixelShaderResource> m_pixelReference;

private:
	Resource<VertexShaderResource> getVertexResource(std::string shaderName);
	Resource<GeometryShaderResource> getGeometryResource(std::string shaderName);
	Resource<PixelShaderResource> getPixelResource(std::string shaderName);

	bool createInputLayout(std::vector<D3D11_INPUT_ELEMENT_DESC>& descriptions, Resource<VertexShaderResource>& vertexReference);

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