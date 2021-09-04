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

template <typename STRUCT>
static HRESULT CreateDefaultVertexBuffer(
	STRUCT* data, size_t count, Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer) {
	buffer.Reset();
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffDesc.Usage = D3D11_USAGE_DEFAULT;
	buffDesc.ByteWidth = (UINT)(sizeof(STRUCT) * count);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check =
		GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.GetAddressOf());
	if (FAILED(check))
		ErrorLogger::logError(
			"(SimpleDirectX::CreateDefaultVertexBuffer) Failed creating vertex buffer!\n", check);
	return check;
}

template <typename STRUCT>
static HRESULT CreateImmutableVertexBuffer(
	STRUCT* data, size_t count, Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer) {
	buffer.Reset();
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffDesc.Usage = D3D11_USAGE_IMMUTABLE;
	buffDesc.ByteWidth = (UINT)(sizeof(STRUCT) * count);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check =
		GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.GetAddressOf());
	if (FAILED(check))
		ErrorLogger::logError(
			"(SimpleDirectX::CreateImmutableVertexBuffer) Failed creating vertex buffer!\n", check);
	return check;
}

template <typename STRUCT>
static HRESULT CreateVertexBuffer(
	STRUCT* data, size_t count, Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer, D3D11_USAGE usage) {
	buffer.Reset();
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	buffDesc.Usage = usage;
	buffDesc.ByteWidth = (UINT)(sizeof(STRUCT) * count);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check =
		GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.GetAddressOf());
	if (FAILED(check))
		ErrorLogger::logError(
			"(SimpleDirectX::CreateVertexBuffer) Failed creating vertex buffer!\n", check);
	return check;
}

template <typename STRUCT>
static HRESULT CreateDefaultConstantBuffer(
	STRUCT* data, Microsoft::WRL::ComPtr<ID3D11Buffer>& buffer) {
	buffer.Reset();
	D3D11_BUFFER_DESC buffDesc;
	memset(&buffDesc, 0, sizeof(buffDesc));
	buffDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	buffDesc.Usage = D3D11_USAGE_DEFAULT;
	buffDesc.ByteWidth = (UINT)sizeof(STRUCT);

	D3D11_SUBRESOURCE_DATA buffData;
	buffData.pSysMem = data;

	HRESULT check =
		GetDevice()->CreateBuffer(&buffDesc, data ? &buffData : NULL, buffer.GetAddressOf());
	if (FAILED(check))
		ErrorLogger::logError(
			"(SimpleDirectX::CreateDefaultConstantBuffer) Failed creating constant buffer!\n",
			check);
	return check;
}

class Layer {
private:
	bool m_initilized = false;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> m_tex2D;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srv;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_rtv;
	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_uav;

public:
	Layer();
	Layer(XMUINT2 size, DXGI_FORMAT format, UINT d3d11_bind_flags,
		D3D11_USAGE usage = D3D11_USAGE::D3D11_USAGE_DEFAULT);
	bool set(XMUINT2 size, DXGI_FORMAT format, UINT d3d11_bind_flags,
		D3D11_USAGE usage = D3D11_USAGE::D3D11_USAGE_DEFAULT);
	void reset();
	bool isInitilized() const;

	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> getSRV();
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> getRTV();
	Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> getUAV();
	D3D11_TEXTURE2D_DESC getDescription() const;
};

template <typename STRUCT>
class VertexBuffer : public Microsoft::WRL::ComPtr<ID3D11Buffer>, public vector<STRUCT> {
private:
	D3D11_USAGE m_buffUsage;
	size_t m_bufferSize = 0;
	void createBuffer();

public:
	size_t getBufferSize() const;
	void updateBuffer();
	void bind(UINT register_slot = 0);
	void drawCall();

	VertexBuffer(D3D11_USAGE usage = D3D11_USAGE_DEFAULT);
};

template <typename STRUCT> class ConstantBuffer : public Microsoft::WRL::ComPtr<ID3D11Buffer> {
private:
	bool m_initilized = false;
	bool createBuffer();

public:
	ConstantBuffer();

	bool init();

	void update(const STRUCT& data);

	void bindVS(UINT slot);
	void bindGS(UINT slot);
	void bindPS(UINT slot);
	void bindCS(UINT slot);
};

template <typename STRUCT> inline bool ConstantBuffer<STRUCT>::init() { return createBuffer(); }

template <typename STRUCT> inline bool ConstantBuffer<STRUCT>::createBuffer() {
	m_initilized = true;
	Microsoft::WRL::ComPtr<ID3D11Buffer>::Reset();

	HRESULT hr = CreateDefaultConstantBuffer<STRUCT>(nullptr, *this);
	return !FAILED(hr);
}

template <typename STRUCT>
inline ConstantBuffer<STRUCT>::ConstantBuffer() : Microsoft::WRL::ComPtr<ID3D11Buffer>() {}

template <typename STRUCT> inline void ConstantBuffer<STRUCT>::update(const STRUCT& data) {
	if (!m_initilized)
		createBuffer();
	GetDeviceContext()->UpdateSubresource(Get(), 0, 0, &data, 0, 0);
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

template <typename STRUCT> inline void VertexBuffer<STRUCT>::createBuffer() {
	size_t size = vector<STRUCT>::size();
	m_bufferSize = size;

	Microsoft::WRL::ComPtr<ID3D11Buffer>::Reset();
	if (size > 0) {
		CreateVertexBuffer(vector<STRUCT>::data(), size, *this, m_buffUsage);
	}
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

template <typename STRUCT> inline VertexBuffer<STRUCT>::VertexBuffer(D3D11_USAGE usage) {
	m_buffUsage = usage;
}
