#pragma once

struct VertexShaderResource {
	Microsoft::WRL::ComPtr<ID3DBlob> m_blob; // used when creating input layout
	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
};

struct GeometryShaderResource {
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> m_geometryShader;
};

struct PixelShaderResource {
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
};