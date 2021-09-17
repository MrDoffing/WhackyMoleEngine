#include "pch.h"
#include "ShaderSet.h"
#include "Graphics.h"
#include "ErrorLogger.h"

bool ShaderSet::isLoaded() const { return m_loaded; }

bool ShaderSet::createShaders(LPCWSTR vertexName, LPCWSTR geometryName, LPCWSTR fragmentName,
	D3D11_INPUT_ELEMENT_DESC* inputDesc, int inputDescCount) 
{

	// Add filePath

	std::string filePath = SHADERPATH;

	std::string vertexShaderPathName = filePath + toString(vertexName);
	std::wstring vertexWideString(vertexShaderPathName.begin(), vertexShaderPathName.end());
	LPCWSTR vertexShaderName = vertexWideString.c_str();

	std::string geometryShaderPathName = filePath + toString(geometryName);
	std::wstring geometryWideString(geometryShaderPathName.begin(), geometryShaderPathName.end());
	LPCWSTR geometryShaderName = geometryWideString.c_str();

	std::string fragmentShaderPathName = filePath + toString(fragmentName);
	std::wstring fragmentWideString(fragmentShaderPathName.begin(), fragmentShaderPathName.end());
	LPCWSTR fragmentShaderName = fragmentWideString.c_str();

	ID3D11Device* device = Graphics::getDevice();

	// comppile & create vertex shader
	m_loaded = true;
	bool check = true;
	Microsoft::WRL::ComPtr<ID3DBlob> pVS;
	HRESULT result = CreateVertexShader(m_vertexShader, vertexShaderName, "main", pVS);
	if (FAILED(result))
		return false;

	// create input layout
	HRESULT res;
	res = device->CreateInputLayout(inputDesc, inputDescCount, pVS->GetBufferPointer(),
		pVS->GetBufferSize(), m_vertexLayout.ReleaseAndGetAddressOf());
	if (FAILED(res)) 
	{
		ErrorLogger::messageBox(res,
			"(ShaderSet::createShaders) Failed creating InputLayout\n" + toString(vertexShaderName) + "\n" +
			toString(geometryShaderName) + "\n" + toString(fragmentShaderName));
		check = false;
	}

	// compile & create geometry and fragment shader
	if (geometryName != nullptr && FAILED(CreateGeometryShader(m_geometryShader, geometryShaderName, "main")))
		return false;
	if (fragmentName != nullptr && FAILED(CreateFragmentShader(m_pixelShader, fragmentShaderName, "main")))
		return false;
	return true;
}

void ShaderSet::bindShadersAndLayout() 
{
	ID3D11DeviceContext* deviceContext = Graphics::getDeviceContext();

	deviceContext->VSSetShader(m_vertexShader.Get(), nullptr, 0);
	deviceContext->HSSetShader(nullptr, nullptr, 0);
	deviceContext->DSSetShader(nullptr, nullptr, 0);
	deviceContext->GSSetShader(m_geometryShader.Get(), nullptr, 0);
	deviceContext->PSSetShader(m_pixelShader.Get(), nullptr, 0);

	deviceContext->IASetInputLayout(m_vertexLayout.Get());
}

void ShaderSet::clearShaderBindings() 
{
	ID3D11DeviceContext* deviceContext = Graphics::getDeviceContext();

	deviceContext->VSSetShader(nullptr, nullptr, 0);
	deviceContext->HSSetShader(nullptr, nullptr, 0);
	deviceContext->DSSetShader(nullptr, nullptr, 0);
	deviceContext->GSSetShader(nullptr, nullptr, 0);
	deviceContext->PSSetShader(nullptr, nullptr, 0);
}

Microsoft::WRL::ComPtr<ID3D11InputLayout> ShaderSet::getInputLayout() { return m_vertexLayout; }

Microsoft::WRL::ComPtr<ID3D11VertexShader> ShaderSet::getVertexShader() { return m_vertexShader; }

Microsoft::WRL::ComPtr<ID3D11GeometryShader> ShaderSet::getGeometryShader() { return m_geometryShader; }

Microsoft::WRL::ComPtr<ID3D11PixelShader> ShaderSet::getPixelShader() { return m_pixelShader; }

ShaderSet::ShaderSet(LPCWSTR vertexName, LPCWSTR geometryName, LPCWSTR fragmentName,
	D3D11_INPUT_ELEMENT_DESC* inputDesc, int inputDescCount) 
{
	createShaders(vertexName, geometryName, fragmentName, inputDesc, inputDescCount);
}

ShaderSet::ShaderSet() {}

ShaderSet::~ShaderSet() {}
