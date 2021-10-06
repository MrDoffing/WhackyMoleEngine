#include "pch.h"
#include "ShaderSet.h"
#include "Graphics.h"
#include "ErrorLogger.h"

ResourceRepository<VertexShader> ShaderSet::m_repository_vertexShaders = ResourceRepository<VertexShader>(SHADERPATH);
ResourceRepository<GeometryShader> ShaderSet::m_repository_geometryShaders = ResourceRepository<GeometryShader>(SHADERPATH);
ResourceRepository<PixelShader> ShaderSet::m_repository_pixelShaders = ResourceRepository<PixelShader>(SHADERPATH);

bool ShaderSet::isLoaded() const { return m_loaded; }

bool ShaderSet::createShaders(std::string vertexName, std::string geometryName, std::string fragmentName,
	D3D11_INPUT_ELEMENT_DESC* inputDesc, int inputDescCount)
{
	// create vertex
	m_vertexReference = m_repository_vertexShaders.get(vertexName);
	if (m_vertexReference.get() == nullptr)
		return false;
	// create input layout
	m_inputDescriptions.resize(inputDescCount);
	memcpy(m_inputDescriptions.data(), inputDesc, sizeof(D3D11_INPUT_ELEMENT_DESC) * inputDescCount);
	if (!createInputLayout(m_inputDescriptions, m_vertexReference))
		return false;

	// create geometry
	if (geometryName != "") 
	{
		m_geometryReference = m_repository_geometryShaders.get(geometryName);
		if (m_geometryReference.get() == nullptr)
			return false;
	}
	// create pixel
	if (fragmentName != "") 
	{
		m_pixelReference = m_repository_pixelShaders.get(fragmentName);
		if (m_pixelReference.get() == nullptr)
			return false;
	}

	m_loaded = true;
	return true;
}

void ShaderSet::bindShadersAndLayout()
{
	ID3D11DeviceContext* deviceContext = Graphics::getDeviceContext();

	if (m_vertexReference.get())
		deviceContext->VSSetShader(m_vertexReference->m_vertexShader.Get(), nullptr, 0);
	deviceContext->HSSetShader(nullptr, nullptr, 0);
	deviceContext->DSSetShader(nullptr, nullptr, 0);
	if (m_geometryReference.get())
		deviceContext->GSSetShader(m_geometryReference->m_geometryShader.Get(), nullptr, 0);
	if (m_pixelReference.get())
		deviceContext->PSSetShader(m_pixelReference->m_pixelShader.Get(), nullptr, 0);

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

bool ShaderSet::createInputLayout(std::vector<D3D11_INPUT_ELEMENT_DESC>& descriptions, std::shared_ptr<VertexShader>& vertexReference)
{
	if (vertexReference.get() == nullptr)
		return false;

	// create input layout
	HRESULT res;
	res = GetDevice()->CreateInputLayout(descriptions.data(), (UINT)descriptions.size(), vertexReference->m_blob->GetBufferPointer(),
		vertexReference->m_blob->GetBufferSize(), m_vertexLayout.ReleaseAndGetAddressOf());
	if (FAILED(res))
	{
		ErrorLogger::messageBox(res,
			"(ShaderSet::createInputLayout) Failed creating InputLayout\n" + vertexReference->getPath());
		return false;
	}
	m_layoutTime = vertexReference->getAge();

	return true;
}

bool ShaderSet::updateResources(double dt)
{
	if (m_loaded && m_vertexReference.get()) 
	{
		// check inputlayout age
		if (m_layoutTime < m_vertexReference->getAge()) 
		{
			// update layout
			createInputLayout(m_inputDescriptions, m_vertexReference);
			return true;
		}
	}
	return false;
}

bool ShaderSet::updateRepositories(double dt)
{
	bool anyUpdates = false;
	anyUpdates |= m_repository_vertexShaders.update(dt);
	anyUpdates |= m_repository_geometryShaders.update(dt);
	anyUpdates |= m_repository_pixelShaders.update(dt);
	return anyUpdates;
}

Microsoft::WRL::ComPtr<ID3D11InputLayout> ShaderSet::getInputLayout() { return m_vertexLayout; }

Microsoft::WRL::ComPtr<ID3D11VertexShader> ShaderSet::getVertexShader() {
	if (m_vertexReference.get())
		return m_vertexReference->m_vertexShader;
	return Microsoft::WRL::ComPtr<ID3D11VertexShader>();
}

Microsoft::WRL::ComPtr<ID3D11GeometryShader> ShaderSet::getGeometryShader() {
	if (m_geometryReference.get())
		return m_geometryReference->m_geometryShader;
	return Microsoft::WRL::ComPtr<ID3D11GeometryShader>();
}

Microsoft::WRL::ComPtr<ID3D11PixelShader> ShaderSet::getPixelShader() {
	if (m_pixelReference.get())
		return m_pixelReference->m_pixelShader;
	return Microsoft::WRL::ComPtr<ID3D11PixelShader>();
}
