#pragma once
#include "SimpleDirectX.h"
#include "ResourceRepository.h"

#define SHADERPATH "Source/Shaders/"

struct VertexShader : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3DBlob> m_blob;
	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
	bool _read(std::string path) {
		return SUCCEEDED(CreateVertexShader(m_vertexShader, path, "main", m_blob));
	}
};
struct GeometryShader : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_geometryShader;
	bool _read(std::string path) {
		return SUCCEEDED(CreateGeometryShader(m_geometryShader, path, "main"));
	}
};
struct PixelShader : public LoadableResource {
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
	bool _read(std::string path) {
		return SUCCEEDED(CreateFragmentShader(m_pixelShader, path, "main"));
	}
};

class ShaderSet
{
protected:
	bool m_loaded = false;
	std::vector<D3D11_INPUT_ELEMENT_DESC> m_inputDescriptions;
	Microsoft::WRL::ComPtr<ID3D11InputLayout> m_vertexLayout;
	time_t m_layoutTime = 0;

	static ResourceRepository<VertexShader> m_repository_vertexShaders;
	static ResourceRepository<GeometryShader> m_repository_geometryShaders;
	static ResourceRepository<PixelShader> m_repository_pixelShaders;

	std::shared_ptr<VertexShader> m_vertexReference;
	std::shared_ptr<GeometryShader> m_geometryReference;
	std::shared_ptr<PixelShader> m_pixelReference;

private:

	bool createInputLayout(std::vector<D3D11_INPUT_ELEMENT_DESC>& descriptions, std::shared_ptr<VertexShader>& vertexReference);

public:
	Microsoft::WRL::ComPtr<ID3D11InputLayout> getInputLayout();
	Microsoft::WRL::ComPtr<ID3D11VertexShader> getVertexShader();
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> getGeometryShader();
	Microsoft::WRL::ComPtr<ID3D11PixelShader> getPixelShader();
	bool isLoaded() const;
	bool createShaders(std::string vertexName, std::string geometryName, std::string fragmentName,
		D3D11_INPUT_ELEMENT_DESC* inputDesc = nullptr, int inputDescCount = 0);
	void bindShadersAndLayout();
	static void clearShaderBindings();

	bool updateResources(double dt);
	static bool updateRepositories(double dt);

};