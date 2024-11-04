#include "pch.h"
#include "Graphics3D.h"
#include "Graphics.h"

D3D11_TEXTURE2D_DESC Graphics3D::getTexture2DDescription(Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv)
{
	Microsoft::WRL::ComPtr<ID3D11Resource> resource;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
	D3D11_TEXTURE2D_DESC tex2D_desc;
	rtv->GetResource(resource.GetAddressOf());
	resource.As(&tex2D);
	tex2D->GetDesc(&tex2D_desc);
	return tex2D_desc;
}
D3D11_TEXTURE2D_DESC Graphics3D::getTexture2DDescription(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv)
{
	Microsoft::WRL::ComPtr<ID3D11Resource> resource;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
	D3D11_TEXTURE2D_DESC tex2D_desc;
	srv->GetResource(resource.GetAddressOf());
	resource.As(&tex2D);
	tex2D->GetDesc(&tex2D_desc);
	return tex2D_desc;
}
D3D11_TEXTURE2D_DESC Graphics3D::getTexture2DDescription(Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> uav)
{
	Microsoft::WRL::ComPtr<ID3D11Resource> resource;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
	D3D11_TEXTURE2D_DESC tex2D_desc;
	uav->GetResource(resource.GetAddressOf());
	resource.As(&tex2D);
	tex2D->GetDesc(&tex2D_desc);
	return tex2D_desc;
}

void Graphics3D::OMSetRenderTargets(UINT NumViews, ID3D11RenderTargetView* const* ppRenderTargetViews, ID3D11DepthStencilView* pDepthStencilView)
{
	lockDC();
	GetDeviceContext()->OMSetRenderTargets(NumViews, ppRenderTargetViews, pDepthStencilView);
	unlockDC();
}

void Graphics3D::RSSetViewports(UINT NumViewports, const D3D11_VIEWPORT* pViewports)
{
	lockDC();
	GetDeviceContext()->RSSetViewports(NumViewports, pViewports);
	unlockDC();
}

void Graphics3D::IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY Topology)
{
	lockDC();
	GetDeviceContext()->IASetPrimitiveTopology(Topology);
	unlockDC();
}

void Graphics3D::OMSetBlendState(ID3D11BlendState* pBlendState, const FLOAT BlendFactor[4], UINT SampleMask)
{
	lockDC();
	GetDeviceContext()->OMSetBlendState(pBlendState, BlendFactor, SampleMask);
	unlockDC();
}

void Graphics3D::OMSetDepthStencilState(ID3D11DepthStencilState* pDepthStencilState, UINT StencilRef)
{
	lockDC();
	GetDeviceContext()->OMSetDepthStencilState(pDepthStencilState, StencilRef);
	unlockDC();
}

void Graphics3D::RSSetState(ID3D11RasterizerState* pRasterizerState)
{
	lockDC();
	GetDeviceContext()->RSSetState(pRasterizerState);
	unlockDC();
}

void Graphics3D::VSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	lockDC();
	GetDeviceContext()->VSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
	unlockDC();
}

void Graphics3D::GSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	lockDC();
	GetDeviceContext()->GSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
	unlockDC();
}

void Graphics3D::PSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	lockDC();
	GetDeviceContext()->PSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
	unlockDC();
}

void Graphics3D::VSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer* const* ppConstantBuffers)
{
	lockDC();
	GetDeviceContext()->VSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
	unlockDC();
}

void Graphics3D::GSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer* const* ppConstantBuffers)
{
	lockDC();
	GetDeviceContext()->GSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
	unlockDC();
}

void Graphics3D::PSSetConstantBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer* const* ppConstantBuffers)
{
	lockDC();
	GetDeviceContext()->PSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
	unlockDC();
}

void Graphics3D::VSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState* const* ppSamplers)
{
	lockDC();
	GetDeviceContext()->VSSetSamplers(StartSlot, NumSamplers, ppSamplers);
	unlockDC();
}

void Graphics3D::GSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState* const* ppSamplers)
{
	lockDC();
	GetDeviceContext()->GSSetSamplers(StartSlot, NumSamplers, ppSamplers);
	unlockDC();
}

void Graphics3D::PSSetSamplers(UINT StartSlot, UINT NumSamplers, ID3D11SamplerState* const* ppSamplers)
{
	lockDC();
	GetDeviceContext()->PSSetSamplers(StartSlot, NumSamplers, ppSamplers);
	unlockDC();
}

void Graphics3D::Draw(UINT VertexCount, UINT StartVertexLocation)
{
	lockDC();
	GetDeviceContext()->Draw(VertexCount, StartVertexLocation);
	unlockDC();
}

void Graphics3D::Flush()
{
	lockDC();
	GetDeviceContext()->Flush();
	unlockDC();
}

void Graphics3D::ClearRenderTargetView(ID3D11RenderTargetView* pRenderTargetView, const FLOAT ColorRGBA[4])
{
	lockDC();
	GetDeviceContext()->ClearRenderTargetView(pRenderTargetView, ColorRGBA);
	unlockDC();
}

void Graphics3D::ClearDepthStencilView(ID3D11DepthStencilView* pDepthStencilView, UINT ClearFlags, FLOAT Depth, UINT8 Stencil)
{
	lockDC();
	GetDeviceContext()->ClearDepthStencilView(pDepthStencilView, ClearFlags, Depth, Stencil);
	unlockDC();
}

void Graphics3D::Begin(ID3D11Asynchronous* pAsync)
{
	lockDC();
	GetDeviceContext()->Begin(pAsync);
	unlockDC();
}

void Graphics3D::End(ID3D11Asynchronous* pAsync)
{
	lockDC();
	GetDeviceContext()->End(pAsync);
	unlockDC();
}

HRESULT Graphics3D::GetData(ID3D11Asynchronous* pAsync, void* pData, UINT DataSize, UINT GetDataFlags)
{
	lockDC();
	auto ret = GetDeviceContext()->GetData(pAsync, pData, DataSize, GetDataFlags);
	unlockDC();
	return ret;
}
