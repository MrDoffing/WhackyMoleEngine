#pragma once
#include "Transformation.h"
#include "SimpleDirectX.h"
#include "PipelineState.h"

class DrawableObject : public Transformation 
{
private:
	bool m_visible = true;

	// matrix for translation, rotation and scale
	struct ModelMatrix 
	{
		float4x4 matWorld, matInvTraWorld;
	}; 
	ConstantBuffer<ModelMatrix> m_cbuffer_matrix;

	virtual void _draw(const float4x4& matrix) = 0;
	virtual void _drawShadow(const float4x4& matrix) = 0;
	void drawAndUpdateBuffer(const float4x4& matrix);
	void drawShadowAndUpdateBuffer(const float4x4& matrix);

protected:
	DrawableObject();

	/* Help functions when drawing */
	void VSBindMatrix(const float4x4& matrix, UINT register_slot = 0);
	void GSBindMatrix(const float4x4& matrix, UINT register_slot = 0);
	void PSBindMatrix(const float4x4& matrix, UINT register_slot = 0);
	void updateMatrixBuffer(const float4x4& matrix);
	Microsoft::WRL::ComPtr<ID3D11Buffer> getMatrixBuffer();

public:
	bool isVisible() const;
	void setVisibility(bool state);
	virtual DirectX::BoundingBox getLocalBoundingBox() const = 0;
	DirectX::BoundingBox getBoundingBox();

	void drawShadow();
	void drawShadow(const float4x4& matrix);
	void draw();
	void draw(const float4x4& matrix);
};
