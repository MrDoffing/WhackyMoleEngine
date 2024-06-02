#pragma once
#include "Transformation.h"
#include "ObjectNode.h"
#include "SimpleDirectX.h"
#include "PipelineState.h"

class DrawableObject : public ObjectNode 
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
	virtual std::vector<std::shared_ptr<PipelineInstanceBase>> _getShadowInstances(const float4x4 matrix);
	virtual void onTransformChange() override {}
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
	virtual DirectX::BoundingBox getLocalBoundingBox() const;
	DirectX::BoundingBox getBoundingBox();

	virtual void draw();
	virtual void draw(const float4x4& matrix);
	virtual std::vector<std::shared_ptr<PipelineInstanceBase>> getShadowInstances();
	virtual std::vector<std::shared_ptr<PipelineInstanceBase>> getShadowInstances(const float4x4& matrix);
};
