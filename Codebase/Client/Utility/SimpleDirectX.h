#pragma once
#include "ErrorLogger.h"

ID3D11Device* GetDevice();
ID3D11DeviceContext* GetDeviceContext();
static std::mutex s_DCMutex; //device context is not thread safe (https://docs.microsoft.com/en-us/windows/win32/direct3d11/overviews-direct3d-11-render-multi-thread-intro)

/* Transform LPCSWTR to string and returns it */
std::string toString(LPCWSTR LPCWstring);
/* Transform string to wstring and return it. Call wstring::c_str() after to transform to LPCSWTR. */
std::wstring toWideString(const std::string& s);

/*
* Create vertex buffer from template.
* Set data pointer and count parameters to fill buffer on creation. Set NULL if not desired.
* Returns false if failed.
*/
template <typename STRUCT>
static bool CreateVertexBuffer(Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer, D3D11_USAGE usage = D3D11_USAGE_DEFAULT, STRUCT* data = NULL, size_t count = 0)
{
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffDesc.Usage = usage;
	buffDesc.ByteWidth = (UINT)(sizeof(STRUCT) * count);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check = GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.ReleaseAndGetAddressOf());
	if (FAILED(check))
	{
		ErrorLogger::logError(
			"(SimpleDirectX::CreateVertexBuffer) Failed creating vertex buffer!\n", check);
		return false;
	}
	return true;
}

/*
* Create index buffer from template.
* Set data pointer and count parameters to fill buffer on creation. Set NULL if not desired.
* Returns false if failed.
*/
template <typename STRUCT>
static bool CreateIndexBuffer(Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer, D3D11_USAGE usage = D3D11_USAGE_DEFAULT, STRUCT* data = NULL, size_t count = 0)
{
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	buffDesc.Usage = usage;
	buffDesc.ByteWidth = (UINT)(sizeof(STRUCT) * count);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check = GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.ReleaseAndGetAddressOf());
	if (FAILED(check))
	{
		ErrorLogger::logError(
			"(SimpleDirectX::CreateIndexBuffer) Failed creating index buffer!\n", check);
		return false;
	}
	return true;
}

/*
* Creates contant buffer from template. Uses 'D3D11_USAGE_DEFAULT' as usage.
* Give pointer to data to set buffer data on creation, NULL if not desired.
* Returns false if failed.
*/
template <typename STRUCT>
static bool CreateConstantBuffer(Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer, D3D11_USAGE usage = D3D11_USAGE_DEFAULT, STRUCT* data = NULL) {
	buffer.Reset();
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	buffDesc.Usage = usage;
	buffDesc.ByteWidth = (UINT)sizeof(STRUCT);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check = GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.ReleaseAndGetAddressOf());
	if (FAILED(check))
	{
		ErrorLogger::logError(
			"(SimpleDirectX::CreateConstantBuffer) Failed creating constant buffer!\n", check);
	}
	return true;
}

/*
* Creates SRV from Texture2D.
* Returns false if failed.
*/
bool CreateShaderResourceView(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& SRV, const Microsoft::WRL::ComPtr<ID3D11Texture2D>& tex2D);
/*
* Creates RTV from Texture2D.
* Returns false if failed.
*/
bool CreateRenderTargetView(Microsoft::WRL::ComPtr<ID3D11RenderTargetView>& RTV, const Microsoft::WRL::ComPtr<ID3D11Texture2D>& tex2D);
/*
* Creates Texture2D from input parameters.
* Returns false if failed.
*/
bool CreateTexture2D(Microsoft::WRL::ComPtr<ID3D11Texture2D>& tex2D, DirectX::XMINT2 size, DXGI_FORMAT format, D3D11_USAGE usage, UINT bindFlags);

/* Compile vertex shader from file */
HRESULT CreateVertexShader(Microsoft::WRL::ComPtr<ID3D11VertexShader>& shader, std::string filename, std::string entryPoint, Microsoft::WRL::ComPtr<ID3DBlob>& blob);
HRESULT CreateVertexShader_CSO(Microsoft::WRL::ComPtr<ID3D11VertexShader>& shader, std::string filename, Microsoft::WRL::ComPtr<ID3DBlob>& blob);
/* Compile geometry shader from file */
HRESULT CreateGeometryShader(Microsoft::WRL::ComPtr<ID3D11GeometryShader>& shader, std::string filename, std::string entryPoint);
HRESULT CreateGeometryShader_CSO(Microsoft::WRL::ComPtr<ID3D11GeometryShader>& shader, std::string filename);
/* Compile fragment shader from file */
HRESULT CreateFragmentShader(Microsoft::WRL::ComPtr<ID3D11PixelShader>& shader, std::string filename, std::string entryPoint);
HRESULT CreateFragmentShader_CSO(Microsoft::WRL::ComPtr<ID3D11PixelShader>& shader, std::string filename);

/*
* Class manages vector defined by template class. Class also handles the vertex buffer resource.
*/
template <typename STRUCT>
class VertexBuffer : public Microsoft::WRL::ComPtr<ID3D11Buffer>, public std::vector<STRUCT>
{
private:
	D3D11_USAGE m_buffUsage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	size_t m_bufferElementCapacity = 0;

private:
	/* Create vertex buffer from template description and template data. Returns false if failed */
	bool createBuffer();

public:
	/* Sets buffer usage and creates vertex buffer from template description and template data */
	bool init(D3D11_USAGE usage = D3D11_USAGE_DEFAULT);

	/* returns number of elements, allocated in buffer resource (May not match template vector size) */
	size_t getBufferElementCapacity() const;

	/* Updates buffer resource from template data. Recreates resource buffer if size changed or if not yet initilized */
	void updateBuffer();

	/* Bind as vertex resource */
	void bind(UINT register_slot = 0);
	/* Calls draw method from deviceContext. Draws entire resource buffer. */
	void drawCall();
};

/*
*
*/
class IndexBuffer : public Microsoft::WRL::ComPtr<ID3D11Buffer>, public std::vector<UINT>
{
private:
	const DXGI_FORMAT m_format = DXGI_FORMAT_R32_UINT; // supports 'DXGI_FORMAT_R32_UINT' and 'DXGI_FORMAT_R16_UINT'
	D3D11_USAGE m_buffUsage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	size_t m_bufferElementCapacity = 0;

private:
	/* Create index buffer from template description and template data. Returns false if failed */
	bool createBuffer();

public:
	/* Sets buffer usage and creates index buffer from template description and template data */
	bool init(D3D11_USAGE usage = D3D11_USAGE_DEFAULT);

	/* returns number of elements, allocated in buffer resource (May not match template vector size) */
	size_t getBufferElementCapacity() const;
	/* get resource format used when binding */
	DXGI_FORMAT getFormat() const;

	/* Updates buffer resource from template data. Recreates resource buffer if size changed or if not yet initilized */
	void updateBuffer();

	/* Bind as index resource */
	void bind();
	/* Calls draw method from deviceContext. Draws entire resource buffer. */
	void drawCall();
};

/*
* Class manages template data and GPU buffer data.
*/
template <typename STRUCT> class ConstantBuffer : public STRUCT, public Microsoft::WRL::ComPtr<ID3D11Buffer>
{
private:
	/* Create constant buffer from template description and template data. Returns false if failed. */
	bool createBuffer();
	bool isInitilized() const;

public:

	/* Initilize class. Creates constant buffer from template description and template data */
	bool init();

	/* Updates buffer resource from template data. Creates buffer resource if not already initilized */
	void updateBuffer();

	/* Set template data */
	void set(const STRUCT& data);

	/* Bind to vertex shader */
	void bindVS(UINT slot);
	/* Bind to geometry shader */
	void bindGS(UINT slot);
	/* Bind to fragment shader */
	void bindPS(UINT slot);
	/* Bind to compute shader */
	void bindCS(UINT slot);
};

template <typename STRUCT> inline bool ConstantBuffer<STRUCT>::init()
{
	return createBuffer();
}

template <typename STRUCT> inline bool ConstantBuffer<STRUCT>::createBuffer()
{
	Microsoft::WRL::ComPtr<ID3D11Buffer>::Reset();

	STRUCT* data = this;
	bool success = CreateConstantBuffer<STRUCT>(*this, D3D11_USAGE_DEFAULT, data);
	return success;
}

template<typename STRUCT>
inline bool ConstantBuffer<STRUCT>::isInitilized() const
{
	return (Microsoft::WRL::ComPtr<ID3D11Buffer>::Get() != nullptr);
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::updateBuffer()
{
	if (!isInitilized())
		createBuffer();
	else
	{
		STRUCT* data = this;
		s_DCMutex.lock();
		GetDeviceContext()->UpdateSubresource(Get(), 0, 0, data, 0, 0);
		s_DCMutex.unlock();
	}
}

template<typename STRUCT>
inline void ConstantBuffer<STRUCT>::set(const STRUCT& data)
{
	*static_cast<STRUCT*>(this) = data;
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindVS(UINT slot)
{
	if (!isInitilized())
		createBuffer();

	s_DCMutex.lock();
	GetDeviceContext()->VSSetConstantBuffers(slot, 1, GetAddressOf());
	s_DCMutex.unlock();
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindGS(UINT slot)
{
	if (!isInitilized())
		createBuffer();

	s_DCMutex.lock();
	GetDeviceContext()->GSSetConstantBuffers(slot, 1, GetAddressOf());
	s_DCMutex.unlock();
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindPS(UINT slot)
{
	if (!isInitilized())
		createBuffer();

	s_DCMutex.lock();
	GetDeviceContext()->PSSetConstantBuffers(slot, 1, GetAddressOf());
	s_DCMutex.unlock();
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindCS(UINT slot)
{
	if (!isInitilized())
		createBuffer();

	s_DCMutex.lock();
	GetDeviceContext()->CSSetConstantBuffers(slot, 1, GetAddressOf());
	s_DCMutex.unlock();
}

template <typename STRUCT> inline bool VertexBuffer<STRUCT>::createBuffer()
{
	size_t capacity = std::vector<STRUCT>::capacity();
	m_bufferElementCapacity = capacity;

	Microsoft::WRL::ComPtr<ID3D11Buffer>::Reset();
	if (capacity > 0)
	{
		return CreateVertexBuffer(*this, m_buffUsage, std::vector<STRUCT>::data(), capacity);
	}
	return true;
}

template<typename STRUCT>
inline bool VertexBuffer<STRUCT>::init(D3D11_USAGE usage)
{
	m_buffUsage = usage;
	return createBuffer();
}

template <typename STRUCT> inline size_t VertexBuffer<STRUCT>::getBufferElementCapacity() const
{
	return m_bufferElementCapacity;
}

template <typename STRUCT> inline void VertexBuffer<STRUCT>::updateBuffer()
{
	if (m_buffUsage == D3D11_USAGE_IMMUTABLE ||
		Microsoft::WRL::ComPtr<ID3D11Buffer>::Get() == nullptr ||
		std::vector<STRUCT>::capacity() != m_bufferElementCapacity)
	{
		createBuffer();
	}
	else if (m_bufferElementCapacity != 0)
	{
		s_DCMutex.lock();
		GetDeviceContext()->UpdateSubresource(Microsoft::WRL::ComPtr<ID3D11Buffer>::Get(), 0, 0, std::vector<STRUCT>::data(), 0, 0);
		s_DCMutex.unlock();
	}
}

template <typename STRUCT> inline void VertexBuffer<STRUCT>::bind(UINT register_slot)
{
	UINT strides = sizeof(STRUCT);
	UINT offset = 0;
	s_DCMutex.lock();
	GetDeviceContext()->IASetVertexBuffers(register_slot, 1, GetAddressOf(), &strides, &offset);
	s_DCMutex.unlock();
}

template <typename STRUCT> inline void VertexBuffer<STRUCT>::drawCall()
{
	s_DCMutex.lock();
	GetDeviceContext()->Draw(std::vector<STRUCT>::size(), 0);
	s_DCMutex.unlock();
}
