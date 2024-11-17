#include "pch.h"
#include "SimpleDirectX.h"
#include "Graphics.h"
#include "FrameworkInclude.h"
#include "ErrorLogger.h"

void lockDC()
{
	Graphics::lockDC();
}

void unlockDC()
{
	Graphics::unlockDC();
}

ID3D11Device* GetDevice()
{
	return Graphics::getDevice();
}

ID3D11DeviceContext* GetDeviceContext()
{
	return Graphics::getDeviceContext();
}

std::string toString(LPCWSTR LPCWstring)
{
	if (LPCWstring == nullptr)
		return "";

	std::wstring wstr(LPCWstring);

	// convert from wide char to narrow char array
	char ch[260];
	char DefChar = ' ';
	WideCharToMultiByte(CP_ACP, 0, LPCWstring, -1, ch, 260, &DefChar, NULL);

	return std::string(ch);
}

std::wstring toWideString(const std::string& s)
{
	int len;
	int slength = (int)s.length() + 1;
	len = MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, 0, 0);
	wchar_t* buf = new wchar_t[len];
	MultiByteToWideChar(CP_ACP, 0, s.c_str(), slength, buf, len);
	std::wstring r(buf);
	delete[] buf;
	return r;
}

bool CreateShaderResourceView(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& SRV, const Microsoft::WRL::ComPtr<ID3D11Texture2D>& tex2D)
{
	if (tex2D.Get() == nullptr)
	{
		ErrorLogger::logError("(SimpleDirectX::CreateShaderResourceView) Tried creating SRV from NULL Texture2D!");
		return false; // Texture2D is NULL
	}
	D3D11_TEXTURE2D_DESC descTex;
	tex2D.Get()->GetDesc(&descTex);
	if (!(descTex.BindFlags & D3D11_BIND_SHADER_RESOURCE))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateShaderResourceView) Tried creating SRV from Texture2D not set with 'D3D11_BIND_SHADER_RESOURCE'!");
		return false; // doesn't have bind flag 'D3D11_BIND_SHADER_RESOURCE
	}

	// Shader Resource View
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	ZeroMemory(&srvDesc, sizeof(D3D11_SHADER_RESOURCE_VIEW_DESC));
	srvDesc.Format = descTex.Format;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = 1;
	srvDesc.Texture2D.MostDetailedMip = 0;
	HRESULT srvHR = GetDevice()->CreateShaderResourceView(
		tex2D.Get(), &srvDesc, SRV.ReleaseAndGetAddressOf());
	if (FAILED(srvHR))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateShaderResourceView) Failed creating SRV!", srvHR);
		return false;
	}

	return true;
}

bool CreateRenderTargetView(Microsoft::WRL::ComPtr<ID3D11RenderTargetView>& RTV, const Microsoft::WRL::ComPtr<ID3D11Texture2D>& tex2D)
{
	if (tex2D.Get() == nullptr)
	{
		ErrorLogger::logError("(SimpleDirectX::CreateRenderTargetView) Tried creating SRV from NULL Texture2D!");
		return false; // Texture2D is NULL
	}
	D3D11_TEXTURE2D_DESC descTex;
	tex2D.Get()->GetDesc(&descTex);
	if (!(descTex.BindFlags & D3D11_BIND_RENDER_TARGET))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateRenderTargetView) Tried creating SRV from Texture2D not set with 'D3D11_BIND_RENDER_TARGET'!");
		return false; // doesn't have bind flag 'D3D11_BIND_SHADER_RESOURCE
	}

	// Shader Resource View
	D3D11_RENDER_TARGET_VIEW_DESC rtvDesc;
	ZeroMemory(&rtvDesc, sizeof(D3D11_RENDER_TARGET_VIEW_DESC));
	rtvDesc.Format = descTex.Format;
	rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
	HRESULT srvHR = GetDevice()->CreateRenderTargetView(tex2D.Get(), &rtvDesc, RTV.ReleaseAndGetAddressOf());
	if (FAILED(srvHR))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateRenderTargetView) Failed creating RTV!", srvHR);
		return false;
	}

	return true;
}

bool CreateTexture2D(Microsoft::WRL::ComPtr<ID3D11Texture2D>& tex2D, DirectX::XMINT2 size, DXGI_FORMAT format, D3D11_USAGE usage, UINT bindFlags, D3D11_SUBRESOURCE_DATA* initData)
{
	// Texture2D
	D3D11_TEXTURE2D_DESC descTex;
	descTex.Width = size.x;
	descTex.Height = size.y;
	descTex.ArraySize = 1;
	descTex.MipLevels = 1;
	descTex.Format = format;
	descTex.Usage = usage;
	descTex.BindFlags = bindFlags;
	descTex.CPUAccessFlags = 0;
	descTex.MiscFlags = 0;
	descTex.SampleDesc.Count = 1;
	descTex.SampleDesc.Quality = 0;
	HRESULT res = GetDevice()->CreateTexture2D(&descTex, initData, tex2D.ReleaseAndGetAddressOf());
	if (FAILED(res))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateTexture2D) Failed creating Texture2D!", res);
		return false;
	}
	return true;
}

HRESULT CreateVertexShader(Microsoft::WRL::ComPtr<ID3D11VertexShader>& shader, std::string filename, std::string entryPoint, Microsoft::WRL::ComPtr<ID3DBlob>& blob)
{
	ID3D11Device* device = GetDevice();

	std::wstring twstr = toWideString(filename);
	LPCWSTR wstr = twstr.c_str(); // must store wstring before converting it to lpcswtr!

	ID3DBlob* pVS = nullptr;
	ID3DBlob* errorBlob = nullptr;

	FrameworkInclude frameworkInclude;

	// https://msdn.microsoft.com/en-us/library/windows/desktop/hh968107(v=vs.85).aspx
	HRESULT result = D3DCompileFromFile(wstr,	// filename
		nullptr,								// optional macros
		&frameworkInclude,						// optional include files
		entryPoint.c_str(),						// entry point
		"vs_5_0",								// shader model (target)
		D3DCOMPILE_DEBUG,						// shader compile options (DEBUGGING)
		0,										// IGNORE...DEPRECATED.
		blob.GetAddressOf(),					// double pointer to ID3DBlob
		&errorBlob								// pointer for Error Blob messages.
	);
	if (FAILED(result))
	{
		// compilation failed
		ErrorLogger::messageBox(
			result, "Failed compiling vertex shader with name: " + filename +
			"\nPotential solution is to set shader function name to 'main'");
		if (errorBlob)
		{
			OutputDebugStringA((char*)errorBlob->GetBufferPointer());
			// release "reference" to errorBlob interface object
			errorBlob->Release();
		}
		return result;
	}

	result = device->CreateVertexShader(
		blob.Get()->GetBufferPointer(), blob.Get()->GetBufferSize(), nullptr, shader.ReleaseAndGetAddressOf());
	if (FAILED(result))
		ErrorLogger::messageBox(
			result, "Failed creating vertex shader with name: " + filename);

	return result;
}

HRESULT CreateVertexShader_CSO(Microsoft::WRL::ComPtr<ID3D11VertexShader>& shader, std::string filename, Microsoft::WRL::ComPtr<ID3DBlob>& blob)
{
	std::wstring wstr = toWideString(filename);
	LPCWSTR lpcwstr = wstr.c_str();
	HRESULT blobHR = D3DReadFileToBlob(lpcwstr, blob.ReleaseAndGetAddressOf());
	if (FAILED(blobHR))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateVertexShader_CSO) Failed reading vertex shader file: " + filename, blobHR);
		return blobHR;
	}
	HRESULT hr = GetDevice()->CreateVertexShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, shader.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(SimpleDirectX::CreateVertexShader_CSO) Failed creating vertex shader from bytecode: " + filename, hr);
	return hr;
}

HRESULT CreateGeometryShader(Microsoft::WRL::ComPtr<ID3D11GeometryShader>& shader, std::string filename, std::string entryPoint)
{
	ID3D11Device* device = Graphics::getDevice();

	std::wstring twstr = toWideString(filename);
	LPCWSTR wstr = twstr.c_str(); // must store wstring before converting it to lpcswtr!

	ID3DBlob* pGS = nullptr;
	ID3DBlob* errorBlob = nullptr;

	FrameworkInclude frameworkInclude;

	HRESULT result = D3DCompileFromFile(wstr,	// filename
		nullptr,								// optional macros
		&frameworkInclude,						// optional include files
		entryPoint.c_str(),						// entry point
		"gs_5_0",								// shader model (target)
		D3DCOMPILE_DEBUG,						// shader compile options
		0,										// effect compile options
		&pGS,									// double pointer to ID3DBlob
		&errorBlob								// pointer for Error Blob messages.
	);

	if (FAILED(result))
	{
		// compilation failed
		ErrorLogger::messageBox(
			result, "Failed compiling geometry shader with name: " + filename +
			"\nPotential solution is to set shader function name to 'main'");
		if (errorBlob)
		{
			OutputDebugStringA((char*)errorBlob->GetBufferPointer());
			// release "reference" to errorBlob interface object
			errorBlob->Release();
		}
		if (pGS)
			pGS->Release();
		return result;
	}

	result = device->CreateGeometryShader(pGS->GetBufferPointer(), pGS->GetBufferSize(), nullptr,
		shader.ReleaseAndGetAddressOf());
	if (FAILED(result))
		ErrorLogger::messageBox(result, "Failed creating geometry shader with name: " + filename);

	pGS->Release();
	return result;
}

HRESULT CreateGeometryShader_CSO(Microsoft::WRL::ComPtr<ID3D11GeometryShader>& shader, std::string filename)
{
	std::wstring wstr = toWideString(filename);
	LPCWSTR lpcwstr = wstr.c_str();
	Microsoft::WRL::ComPtr<ID3DBlob> blob;
	HRESULT blobHR = D3DReadFileToBlob(lpcwstr, blob.GetAddressOf());
	if (FAILED(blobHR))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateGeometryShader_CSO) Failed reading geometry shader file: " + filename, blobHR);
		return blobHR;
	}
	HRESULT hr = GetDevice()->CreateGeometryShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, shader.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(SimpleDirectX::CreateGeometryShader_CSO) Failed creating geometry shader from bytecode: " + filename, hr);
	return hr;
}

HRESULT CreateFragmentShader(Microsoft::WRL::ComPtr<ID3D11PixelShader>& shader, std::string filename, std::string entryPoint)
{
	ID3D11Device* device = Graphics::getDevice();

	std::wstring twstr = toWideString(filename);
	LPCWSTR wstr = twstr.c_str(); // must store wstring before converting it to lpcswtr!

	ID3DBlob* pPS = nullptr;
	ID3DBlob* errorBlob = nullptr;

	FrameworkInclude frameworkInclude;

	HRESULT result = D3DCompileFromFile(wstr,	// filename
		nullptr,								// optional macros
		&frameworkInclude,						// optional include files
		entryPoint.c_str(),						// entry point
		"ps_5_0",								// shader model (target)
		D3DCOMPILE_DEBUG,						// shader compile options
		0,										// effect compile options
		&pPS,									// double pointer to ID3DBlob
		&errorBlob								// pointer for Error Blob messages.
	);

	if (FAILED(result))
	{
		// compilation failed
		ErrorLogger::messageBox(
			result, "Failed compiling fragment shader with name: " + filename +
			"\nPotential solution is to set shader function name to 'main'");
		if (errorBlob)
		{
			OutputDebugStringA((char*)errorBlob->GetBufferPointer());
			// release "reference" to errorBlob interface object
			errorBlob->Release();
		}
		if (pPS)
			pPS->Release();
		return result;
	}

	result = device->CreatePixelShader(pPS->GetBufferPointer(), pPS->GetBufferSize(), nullptr,
		shader.ReleaseAndGetAddressOf());
	if (FAILED(result))
		ErrorLogger::messageBox(
			result, "Failed creating fragment shader with name: " + filename);

	// we do not need anymore this COM object, so we release it.
	pPS->Release();
	return result;
}

HRESULT CreateFragmentShader_CSO(Microsoft::WRL::ComPtr<ID3D11PixelShader>& shader, std::string filename)
{
	std::wstring wstr = toWideString(filename);
	LPCWSTR lpcwstr = wstr.c_str();
	Microsoft::WRL::ComPtr<ID3DBlob> blob;
	HRESULT blobHR = D3DReadFileToBlob(lpcwstr, blob.GetAddressOf());
	if (FAILED(blobHR))
	{
		ErrorLogger::logError("(SimpleDirectX::CreateFragmentShader_CSO) Failed reading pixel shader file: " + filename, blobHR);
		return blobHR;
	}
	HRESULT hr = GetDevice()->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, shader.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		ErrorLogger::logError("(SimpleDirectX::CreateFragmentShader_CSO) Failed creating pixel shader from bytecode: " + filename, hr);
	return hr;
}

bool IndexBuffer::createBuffer()
{
	size_t capacity = std::vector<UINT>::capacity();
	m_bufferElementCapacity = capacity;

	Microsoft::WRL::ComPtr<ID3D11Buffer>::Reset();
	if (capacity > 0)
	{
		return CreateIndexBuffer(*this, m_buffUsage, std::vector<UINT>::data(), capacity);
	}
	return true;
}

bool IndexBuffer::init(D3D11_USAGE usage)
{
	m_buffUsage = usage;
	return createBuffer();
}

size_t IndexBuffer::getBufferElementCapacity() const
{
	return m_bufferElementCapacity;
}

DXGI_FORMAT IndexBuffer::getFormat() const
{
	return m_format;
}

void IndexBuffer::updateBuffer()
{
	if (m_buffUsage == D3D11_USAGE_IMMUTABLE ||
		Microsoft::WRL::ComPtr<ID3D11Buffer>::Get() == nullptr ||
		std::vector<UINT>::capacity() != m_bufferElementCapacity)
	{
		createBuffer();
	}
	else if (m_bufferElementCapacity != 0)
	{
		lockDC();
		GetDeviceContext()->UpdateSubresource(Microsoft::WRL::ComPtr<ID3D11Buffer>::Get(), 0, 0, std::vector<UINT>::data(), 0, 0);
		unlockDC();
	}
}

void IndexBuffer::bind()
{
	lockDC();
	GetDeviceContext()->IASetIndexBuffer(Microsoft::WRL::ComPtr<ID3D11Buffer>::Get(), m_format, 0);
	unlockDC();
}

void IndexBuffer::drawCall()
{
	lockDC();
	GetDeviceContext()->DrawIndexed((UINT)std::vector<UINT>::size(), (UINT)0, (INT)0);
	unlockDC();
}

bool Texture::create(DirectX::XMINT2 size, DXGI_FORMAT format) { return create(size, D3D11_BIND_SHADER_RESOURCE, format); }

bool Texture::load(std::string path)
{
	std::wstring str = toWideString(path);

	m_SRV.Reset();
	Microsoft::WRL::ComPtr<ID3D11Resource> resource;
	HRESULT res = DirectX::CreateWICTextureFromFile(GetDevice(), str.c_str(),
		resource.GetAddressOf(), m_SRV.ReleaseAndGetAddressOf());
	if (FAILED(res))
	{
		ErrorLogger::logError("(Texture::Load) Failed to create SRV buffer from file! Path: " + path, res);
		return false;
	}

	resource.As(&m_tex2D);
	CD3D11_TEXTURE2D_DESC texDesc;
	m_tex2D->GetDesc(&texDesc);

	m_size = DirectX::XMINT2(texDesc.Width, texDesc.Height);
	m_loaded = true;
	return true;
}

Texture::~Texture() {}

bool Texture::create(DirectX::XMINT2 size, D3D11_BIND_FLAG bindFlags, DXGI_FORMAT format)
{ 	// texture 2d
	m_size = size;

	if (!CreateTexture2D(m_tex2D, size, format, D3D11_USAGE::D3D11_USAGE_DEFAULT, bindFlags))
		return false;

	if (!CreateShaderResourceView(m_SRV, m_tex2D))
		return false;

	m_loaded = true;
	return true;
}

bool Texture::isLoaded() const { return m_loaded; }

DirectX::XMINT2 Texture::getSize() const { return m_size; }

Microsoft::WRL::ComPtr<ID3D11Texture2D>& Texture::getTex2D() { return m_tex2D; }

Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& Texture::getSRV() { return m_SRV; }

Microsoft::WRL::ComPtr<ID3D11RenderTargetView>& RenderTexture::getRTV() { return m_RTV; }

bool RenderTexture::create(DirectX::XMINT2 size, DXGI_FORMAT format)
{
	if (!Texture::create(
		size, (D3D11_BIND_FLAG)(D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET), format))
		return false;

	if (!CreateRenderTargetView(m_RTV, m_tex2D))
		return false;

	return true;
}

bool RenderTexture::load(std::string path)
{
	std::wstring str = toWideString(path);
	// create SRV and Tex2D
	m_SRV.Reset();
	Microsoft::WRL::ComPtr<ID3D11Resource> resource;
	HRESULT res = DirectX::CreateWICTextureFromFileEx(GetDevice(), str.c_str(), 0,
		D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET, 0, 0,
		DirectX::WIC_LOADER_DEFAULT, resource.GetAddressOf(), m_SRV.ReleaseAndGetAddressOf());
	if (FAILED(res))
	{
		ErrorLogger::logError("(RenderTexture::load) Failed to create SRV buffer from file! Path: " + path, res);
		return false;
	}
	// get properties
	m_tex2D.Reset();
	resource.As(&m_tex2D);
	CD3D11_TEXTURE2D_DESC texDesc;
	m_tex2D->GetDesc(&texDesc);
	m_size = DirectX::XMINT2(texDesc.Width, texDesc.Height);

	// create RTV
	if (!CreateRenderTargetView(m_RTV, m_tex2D))
		return false;

	m_loaded = true;
	return true;
}