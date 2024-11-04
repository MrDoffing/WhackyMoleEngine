#include "pch.h"
#include "ShaderSet.h"
#include "Graphics.h"
#include "ErrorLogger.h"
#include "filesystemHelper.h"

bool ShaderSet::isLoaded() const { return m_loaded; }

bool ShaderSet::createShaders(std::string vertexName, std::string geometryName, std::string fragmentName,
	D3D11_INPUT_ELEMENT_DESC* inputDesc, int inputDescCount)
{
	bool failed = false;

	// remove ending as they cannot be specified yet
	vertexName = SimpleFilesystem::cutEnding(vertexName);
	geometryName = SimpleFilesystem::cutEnding(geometryName);
	fragmentName = SimpleFilesystem::cutEnding(fragmentName);

	// create vertex
	m_vertexReference = getVertexResource(vertexName);
	if (!m_vertexReference.isLoaded())
		failed = true;
	else
	{
		// create input layout
		m_inputDescriptions.resize(inputDescCount);
		memcpy(m_inputDescriptions.data(), inputDesc, sizeof(D3D11_INPUT_ELEMENT_DESC) * inputDescCount);
		if (!createInputLayout(m_inputDescriptions, m_vertexReference))
			failed = true;
	}

	// create geometry
	if (geometryName != "")
	{
		m_geometryReference = getGeometryResource(geometryName);
		if (!m_geometryReference.isLoaded())
			failed = true;
	}
	// create pixel
	if (fragmentName != "")
	{
		m_pixelReference = getPixelResource(fragmentName);
		if (!m_pixelReference.isLoaded())
			failed = true;
	}

	if (failed)
		return false;
	else
	{
		m_loaded = true; // loaded succesfully
		return true;
	}
}

void ShaderSet::bindShadersAndLayout()
{
	Graphics::lockDC();
	ID3D11DeviceContext* deviceContext = Graphics::getDeviceContext();

	deviceContext->VSSetShader((m_vertexReference.isLoaded() ? m_vertexReference.get().m_vertexShader.Get() : nullptr), nullptr, 0);
	deviceContext->HSSetShader(nullptr, nullptr, 0);
	deviceContext->DSSetShader(nullptr, nullptr, 0);
	deviceContext->GSSetShader((m_geometryReference.isLoaded() ? m_geometryReference.get().m_geometryShader.Get() : nullptr), nullptr, 0);
	deviceContext->PSSetShader((m_pixelReference.isLoaded() ? m_pixelReference.get().m_pixelShader.Get() : nullptr), nullptr, 0);

	deviceContext->IASetInputLayout(m_vertexLayout.Get());
	Graphics::unlockDC();
}

void ShaderSet::clearShaderBindings()
{
	Graphics::lockDC();
	ID3D11DeviceContext* deviceContext = Graphics::getDeviceContext();

	deviceContext->VSSetShader(nullptr, nullptr, 0);
	deviceContext->HSSetShader(nullptr, nullptr, 0);
	deviceContext->DSSetShader(nullptr, nullptr, 0);
	deviceContext->GSSetShader(nullptr, nullptr, 0);
	deviceContext->PSSetShader(nullptr, nullptr, 0);
	Graphics::unlockDC();
}

Resource<VertexShaderResource> ShaderSet::getVertexResource(std::string shaderName)
{
	const bool asynchronous = false;
	return VertexShaderRepository::getInstance()->get(shaderName, asynchronous);
}

Resource<GeometryShaderResource> ShaderSet::getGeometryResource(std::string shaderName)
{
	const bool asynchronous = false;
	return GeometryShaderRepository::getInstance()->get(shaderName, asynchronous);
}

Resource<PixelShaderResource> ShaderSet::getPixelResource(std::string shaderName)
{
	const bool asynchronous = false;
	return PixelShaderRepository::getInstance()->get(shaderName, asynchronous);
}

bool ShaderSet::createInputLayout(std::vector<D3D11_INPUT_ELEMENT_DESC>& descriptions, Resource<VertexShaderResource>& vertexReference)
{
	if (!vertexReference.isLoaded())
		return false;

	// create input layout
	HRESULT res;
	res = GetDevice()->CreateInputLayout(descriptions.data(), (UINT)descriptions.size(), vertexReference.get().m_blob->GetBufferPointer(),
		vertexReference.get().m_blob->GetBufferSize(), m_vertexLayout.ReleaseAndGetAddressOf());
	if (FAILED(res))
	{
		ErrorLogger::messageBox(res,
			"(ShaderSet::createInputLayout) Failed creating InputLayout\n" + vertexReference.getPath());
		return false;
	}
	m_layoutTime = vertexReference.getAge();

	return true;
}

bool ShaderSet::updateResources(double dt)
{
	if (m_loaded && m_vertexReference.isLoaded())
	{
		// check inputlayout age
		if (m_layoutTime < m_vertexReference.getAge())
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
	anyUpdates |= VertexShaderRepository::getInstance()->update(dt);
	anyUpdates |= GeometryShaderRepository::getInstance()->update(dt);
	anyUpdates |= PixelShaderRepository::getInstance()->update(dt);

	return anyUpdates;
}

Microsoft::WRL::ComPtr<ID3D11InputLayout> ShaderSet::getInputLayout() { return m_vertexLayout; }

Microsoft::WRL::ComPtr<ID3D11VertexShader> ShaderSet::getVertexShader()
{
	if (m_vertexReference.isLoaded())
		return m_vertexReference.get().m_vertexShader;
	return Microsoft::WRL::ComPtr<ID3D11VertexShader>();
}

Microsoft::WRL::ComPtr<ID3D11GeometryShader> ShaderSet::getGeometryShader()
{
	if (m_geometryReference.isLoaded())
		return m_geometryReference.get().m_geometryShader;
	return Microsoft::WRL::ComPtr<ID3D11GeometryShader>();
}

Microsoft::WRL::ComPtr<ID3D11PixelShader> ShaderSet::getPixelShader()
{
	if (m_pixelReference.isLoaded())
		return m_pixelReference.get().m_pixelShader;
	return Microsoft::WRL::ComPtr<ID3D11PixelShader>();
}
