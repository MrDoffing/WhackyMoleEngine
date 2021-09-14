#pragma once
#include <iostream>
#include "SimpleDirectX.h"

#define SHADERPATH "Source/Graphics/Shaders/"

class ShaderSet {
protected:
	bool m_loaded = false;
	Microsoft::WRL::ComPtr<ID3D11InputLayout> m_vertexLayout;

	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_geometryShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;

public:
	Microsoft::WRL::ComPtr<ID3D11InputLayout> getInputLayout();
	Microsoft::WRL::ComPtr<ID3D11VertexShader> getVertexShader();
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> getGeometryShader();
	Microsoft::WRL::ComPtr<ID3D11PixelShader> getPixelShader();
	bool isLoaded() const;
	bool createShaders(LPCWSTR vertexName, LPCWSTR geometryName, LPCWSTR fragmentName,
		D3D11_INPUT_ELEMENT_DESC* inputDesc = nullptr, int inputDescCount = 0);
	void bindShadersAndLayout();
	static void clearShaderBindings();

	ShaderSet(LPCWSTR vertexName, LPCWSTR geometryName, LPCWSTR fragmentName,
		D3D11_INPUT_ELEMENT_DESC* inputDesc = nullptr, int inputDescCount = 0);
	ShaderSet();
	~ShaderSet();
};