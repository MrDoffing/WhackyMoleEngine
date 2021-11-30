#include "pch.h"
#include "ShaderSet.h"
#include "Graphics.h"
#include "ErrorLogger.h"

ResourceRepository<VertexLoaderHLSL> ShaderSet::m_repository_vertexShaders_hlsl = ResourceRepository<VertexLoaderHLSL>(SHADERPATH_HLSL);
ResourceRepository<GeometryLoaderHLSL> ShaderSet::m_repository_geometryShaders_hlsl = ResourceRepository<GeometryLoaderHLSL>(SHADERPATH_HLSL);
ResourceRepository<PixelLoaderHLSL> ShaderSet::m_repository_pixelShaders_hlsl = ResourceRepository<PixelLoaderHLSL>(SHADERPATH_HLSL);

ResourceRepository<VertexLoaderCSO> ShaderSet::m_repository_vertexShaders_cso = ResourceRepository<VertexLoaderCSO>(SHADERPATH_CSO);
ResourceRepository<GeometryLoaderCSO> ShaderSet::m_repository_geometryShaders_cso = ResourceRepository<GeometryLoaderCSO>(SHADERPATH_CSO);
ResourceRepository<PixelLoaderCSO> ShaderSet::m_repository_pixelShaders_cso = ResourceRepository<PixelLoaderCSO>(SHADERPATH_CSO);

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
	if (m_vertexReference.get() == nullptr)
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
		if (m_geometryReference.get() == nullptr)
			failed = true;
	}
	// create pixel
	if (fragmentName != "")
	{
		m_pixelReference = getPixelResource(fragmentName);
		if (m_pixelReference.get() == nullptr)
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

	deviceContext->VSSetShader((m_vertexReference.get() ? m_vertexReference->m_vertexShader.Get() : nullptr), nullptr, 0);
	deviceContext->HSSetShader(nullptr, nullptr, 0);
	deviceContext->DSSetShader(nullptr, nullptr, 0);
	deviceContext->GSSetShader((m_geometryReference.get() ? m_geometryReference->m_geometryShader.Get() : nullptr), nullptr, 0);
	deviceContext->PSSetShader((m_pixelReference.get() ? m_pixelReference->m_pixelShader.Get() : nullptr), nullptr, 0);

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

std::shared_ptr<VertexShaderResource> ShaderSet::getVertexResource(std::string shaderName)
{
	if (READCSO)
		return m_repository_vertexShaders_cso.get(APPENDENDING_CSO(shaderName));
	else
		return m_repository_vertexShaders_hlsl.get(APPENDENDING_HLSL(shaderName));
}

std::shared_ptr<GeometryShaderResource> ShaderSet::getGeometryResource(std::string shaderName)
{
	if (READCSO)
		return m_repository_geometryShaders_cso.get(APPENDENDING_CSO(shaderName));
	else
		return m_repository_geometryShaders_hlsl.get(APPENDENDING_HLSL(shaderName));
}

std::shared_ptr<PixelShaderResource> ShaderSet::getPixelResource(std::string shaderName)
{
	if (READCSO)
		return m_repository_pixelShaders_cso.get(APPENDENDING_CSO(shaderName));
	else
		return m_repository_pixelShaders_hlsl.get(APPENDENDING_HLSL(shaderName));
}

bool ShaderSet::createInputLayout(std::vector<D3D11_INPUT_ELEMENT_DESC>& descriptions, std::shared_ptr<VertexShaderResource>& vertexReference)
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
	anyUpdates |= m_repository_vertexShaders_hlsl.update(dt);
	anyUpdates |= m_repository_geometryShaders_hlsl.update(dt);
	anyUpdates |= m_repository_pixelShaders_hlsl.update(dt);

	/* CSO files should not be possible to hotreload */
	/* Uncomment code if hotreloading CSO files is desired */
	//anyUpdates |= m_repository_vertexShaders_cso.update(dt);
	//anyUpdates |= m_repository_geometryShaders_cso.update(dt);
	//anyUpdates |= m_repository_pixelShaders_cso.update(dt);

	return anyUpdates;
}

Microsoft::WRL::ComPtr<ID3D11InputLayout> ShaderSet::getInputLayout() { return m_vertexLayout; }

Microsoft::WRL::ComPtr<ID3D11VertexShader> ShaderSet::getVertexShader()
{
	if (m_vertexReference.get())
		return m_vertexReference->m_vertexShader;
	return Microsoft::WRL::ComPtr<ID3D11VertexShader>();
}

Microsoft::WRL::ComPtr<ID3D11GeometryShader> ShaderSet::getGeometryShader()
{
	if (m_geometryReference.get())
		return m_geometryReference->m_geometryShader;
	return Microsoft::WRL::ComPtr<ID3D11GeometryShader>();
}

Microsoft::WRL::ComPtr<ID3D11PixelShader> ShaderSet::getPixelShader()
{
	if (m_pixelReference.get())
		return m_pixelReference->m_pixelShader;
	return Microsoft::WRL::ComPtr<ID3D11PixelShader>();
}
