#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <WRL/client.h>
#include <SimpleMath.h>
#include "ErrorLogger.h"

#include <vector>

using namespace std;
using namespace DirectX;
using namespace SimpleMath;

using float2 = DirectX::SimpleMath::Vector2;
using float3 = DirectX::SimpleMath::Vector3;
using float4 = DirectX::SimpleMath::Vector4;
using float4x4 = DirectX::SimpleMath::Matrix;

ID3D11Device* GetDevice();
ID3D11DeviceContext* GetDeviceContext();

/* Transform LPCSWTR to string and returns it */
string toString(LPCWSTR LPCWstring);

/*
* Create vertex buffer from template.
* Set data pointer and count parameters to fill buffer on creation. Set NULL if not desired.
* Returns false if failed.
*/
template <typename STRUCT>
static bool CreateVertexBuffer(
	Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer, D3D11_USAGE usage = D3D11_USAGE_DEFAULT, STRUCT* data = NULL, size_t count = 0) {
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffDesc.Usage = usage;
	buffDesc.ByteWidth = (UINT)(sizeof(STRUCT) * count);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check =
		GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.ReleaseAndGetAddressOf());
	if (FAILED(check)) {
		ErrorLogger::logError(
			"(SimpleDirectX::CreateVertexBuffer) Failed creating vertex buffer!\n", check);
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
static bool CreateConstantBuffer(
	Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer, D3D11_USAGE usage = D3D11_USAGE_DEFAULT, STRUCT* data = NULL) {
	buffer.Reset();
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	buffDesc.Usage = usage;
	buffDesc.ByteWidth = (UINT)sizeof(STRUCT);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check =
		GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.ReleaseAndGetAddressOf());
	if (FAILED(check)) {
		ErrorLogger::logError(
			"(SimpleDirectX::CreateConstantBuffer) Failed creating constant buffer!\n",
			false);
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
bool CreateTexture2D(Microsoft::WRL::ComPtr<ID3D11Texture2D>& tex2D, XMINT2 size, DXGI_FORMAT format, D3D11_USAGE usage, UINT bindFlags);

/* Compile vertex shader from file */
HRESULT CreateVertexShader(Microsoft::WRL::ComPtr<ID3D11VertexShader>& shader, LPCWSTR filename, string entryPoint, Microsoft::WRL::ComPtr<ID3DBlob>& blob);
/* Compile geometry shader from file */
HRESULT CreateGeometryShader(Microsoft::WRL::ComPtr<ID3D11GeometryShader>& shader, LPCWSTR filename, string entryPoint);
/* Compile fragment shader from file */
HRESULT CreateFragmentShader(Microsoft::WRL::ComPtr<ID3D11PixelShader>& shader, LPCWSTR filename, string entryPoint);

/*
* Class manages vector defined by template class. Class also handles the vertex buffer resource.
*/
template <typename STRUCT>
class VertexBuffer : public Microsoft::WRL::ComPtr<ID3D11Buffer>, public vector<STRUCT> {
private:
	D3D11_USAGE m_buffUsage = D3D11_USAGE::D3D11_USAGE_DEFAULT;
	size_t m_bufferSize = 0;

private:
	/* Create vertex buffer from template description and template data. Returns false if failed */
	bool createBuffer();

public:
	/* Sets buffer usage and creates vertex buffer from template description and template data */
	bool init(D3D11_USAGE usage = D3D11_USAGE_DEFAULT);

	/* returns number of elements, allocated in buffer resource (May not match template vector size) */
	size_t getBufferSize() const;

	/* Updates buffer resource from template data. Recreates resource buffer if size changed or if not yet initilized */
	void updateBuffer();

	/* Bind as vertex resource */
	void bind(UINT register_slot = 0);
	/* Calls draw method from deviceContext. Draws entire resource buffer. */
	void drawCall();
};

/*
* Class manages template data and GPU buffer data.
*/
template <typename STRUCT> class ConstantBuffer : public STRUCT, public Microsoft::WRL::ComPtr<ID3D11Buffer> {
private:
	bool m_initilized = false;
	/* Create constant buffer from template description and template data. Returns false if failed. */
	bool createBuffer();

public:

	/* Initilize class. Creates constant buffer from template description and template data */
	bool init();

	/* Updates buffer resource from template data. Creates buffer resource if not already initilized */
	void updateBuffer();

	/* Bind to vertex shader */
	void bindVS(UINT slot);
	/* Bind to geometry shader */
	void bindGS(UINT slot);
	/* Bind to fragment shader */
	void bindPS(UINT slot);
	/* Bind to compute shader */
	void bindCS(UINT slot);
};

template <typename STRUCT> inline bool ConstantBuffer<STRUCT>::init() { return createBuffer(); }

template <typename STRUCT> inline bool ConstantBuffer<STRUCT>::createBuffer() {
	m_initilized = true;
	Microsoft::WRL::ComPtr<ID3D11Buffer>::Reset();

	STRUCT* data = this;
	bool success = CreateConstantBuffer<STRUCT>(*this, D3D11_USAGE_DEFAULT, data);
	return success;
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::updateBuffer() {
	if (!m_initilized)
		createBuffer();
	else 
	{
		STRUCT* data = this;
		GetDeviceContext()->UpdateSubresource(Get(), 0, 0, data, 0, 0);
	}
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindVS(UINT slot) {
	if (!m_initilized)
		createBuffer();
	GetDeviceContext()->VSSetConstantBuffers(slot, 1, GetAddressOf());
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindGS(UINT slot) {
	if (!m_initilized)
		createBuffer();
	GetDeviceContext()->GSSetConstantBuffers(slot, 1, GetAddressOf());
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindPS(UINT slot) {
	if (!m_initilized)
		createBuffer();
	GetDeviceContext()->PSSetConstantBuffers(slot, 1, GetAddressOf());
}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::bindCS(UINT slot) {
	if (!m_initilized)
		createBuffer();
	GetDeviceContext()->CSSetConstantBuffers(slot, 1, GetAddressOf());
}

template <typename STRUCT> inline bool VertexBuffer<STRUCT>::createBuffer() {
	size_t size = vector<STRUCT>::size();
	m_bufferSize = size;

	Microsoft::WRL::ComPtr<ID3D11Buffer>::Reset();
	if (size > 0) {
		return CreateVertexBuffer(*this, m_buffUsage, vector<STRUCT>::data(), size);
	}
	return true;
}

template<typename STRUCT>
inline bool VertexBuffer<STRUCT>::init(D3D11_USAGE usage)
{
	m_buffUsage = usage;
	return createBuffer();
}

template <typename STRUCT> inline size_t VertexBuffer<STRUCT>::getBufferSize() const {
	return m_bufferSize;
}

template <typename STRUCT> inline void VertexBuffer<STRUCT>::updateBuffer() {
	if (m_buffUsage == D3D11_USAGE_IMMUTABLE)
		createBuffer();
	else {
		if (vector<STRUCT>::size() != m_bufferSize)
			createBuffer();
		else if (m_bufferSize != 0) {
			GetDeviceContext()->UpdateSubresource(
				Microsoft::WRL::ComPtr<ID3D11Buffer>::Get(), 0, 0, vector<STRUCT>::data(), 0, 0);
		}
	}
}

template <typename STRUCT> inline void VertexBuffer<STRUCT>::bind(UINT register_slot) {
	UINT strides = sizeof(STRUCT);
	UINT offset = 0;
	GetDeviceContext()->IASetVertexBuffers(register_slot, 1, GetAddressOf(), &strides, &offset);
}

template <typename STRUCT> inline void VertexBuffer<STRUCT>::drawCall() {
	GetDeviceContext()->Draw(vector<STRUCT>::size(), 0);
}
