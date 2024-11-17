#pragma once
class Graphics3D
{
public:

	static D3D11_TEXTURE2D_DESC getTexture2DDescription(Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv);
	static D3D11_TEXTURE2D_DESC getTexture2DDescription(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv);
	static D3D11_TEXTURE2D_DESC getTexture2DDescription(Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> uav);

	static void OMSetRenderTargets(
		UINT                   NumViews,
		ID3D11RenderTargetView* const* ppRenderTargetViews,
		ID3D11DepthStencilView* pDepthStencilView
	);

	static void RSSetViewports(
		UINT                 NumViewports,
		const D3D11_VIEWPORT* pViewports
	);

	static void IASetPrimitiveTopology(
		D3D11_PRIMITIVE_TOPOLOGY Topology
	);

	static void OMSetBlendState(
		ID3D11BlendState* pBlendState,
		const FLOAT  BlendFactor[4],
		UINT             SampleMask
	);

	static void OMSetDepthStencilState(
		ID3D11DepthStencilState* pDepthStencilState,
		UINT                    StencilRef
	);

	static void RSSetState(
		ID3D11RasterizerState* pRasterizerState
	);

	static void VSSetShaderResources(
		UINT                     StartSlot,
		UINT                     NumViews,
		ID3D11ShaderResourceView* const* ppShaderResourceViews
	);
	static void GSSetShaderResources(
		UINT                     StartSlot,
		UINT                     NumViews,
		ID3D11ShaderResourceView* const* ppShaderResourceViews
	);
	static void PSSetShaderResources(
		UINT                     StartSlot,
		UINT                     NumViews,
		ID3D11ShaderResourceView* const* ppShaderResourceViews
	);

	static void VSSetConstantBuffers(
		UINT         StartSlot,
		UINT         NumBuffers,
		ID3D11Buffer* const* ppConstantBuffers
	);
	static void GSSetConstantBuffers(
		UINT         StartSlot,
		UINT         NumBuffers,
		ID3D11Buffer* const* ppConstantBuffers
	);
	static void PSSetConstantBuffers(
		UINT         StartSlot,
		UINT         NumBuffers,
		ID3D11Buffer* const* ppConstantBuffers
	);

	static void VSSetSamplers(
		UINT               StartSlot,
		UINT               NumSamplers,
		ID3D11SamplerState* const* ppSamplers
	);
	static void GSSetSamplers(
		UINT               StartSlot,
		UINT               NumSamplers,
		ID3D11SamplerState* const* ppSamplers
	);
	static void PSSetSamplers(
		UINT               StartSlot,
		UINT               NumSamplers,
		ID3D11SamplerState* const* ppSamplers
	);

	static void Draw(
		UINT VertexCount,
		UINT StartVertexLocation
	);

	static void Flush();

	static void ClearRenderTargetView(
		ID3D11RenderTargetView* pRenderTargetView,
		const FLOAT        ColorRGBA[4]
	);

	static void ClearDepthStencilView(
		ID3D11DepthStencilView* pDepthStencilView,
		UINT                   ClearFlags,
		FLOAT                  Depth,
		UINT8                  Stencil
	);

	static void Begin(
		ID3D11Asynchronous* pAsync
	);
	static void End(
		ID3D11Asynchronous* pAsync
	);
	static HRESULT GetData(
		ID3D11Asynchronous* pAsync,
		void* pData,
		UINT               DataSize,
		UINT               GetDataFlags
	);

};

