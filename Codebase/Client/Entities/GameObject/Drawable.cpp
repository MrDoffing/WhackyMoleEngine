#include "pch.h"
#include "Drawable.h"

DirectX::BoundingBox DrawableObject::getBoundingBox()
{
	DirectX::BoundingBox bb_out;
	getLocalBoundingBox().Transform(bb_out, getMatrix());
	return bb_out;
}

void DrawableObject::draw()
{
	if (isVisible()) {
		float4x4 appliedMatrix = getMatrix();
		_draw(appliedMatrix);
		for (size_t i = 0; i < ObjectNode::getChildCount(); i++)
			static_cast<DrawableObject*>(ObjectNode::getChildren()[i].get())->draw(appliedMatrix);
	}
}

void DrawableObject::draw(const float4x4& matrix)
{
	if (isVisible()) {
		float4x4 appliedMatrix = XMMatrixMultiply(getMatrix(), matrix);
		_draw(appliedMatrix);
		for (size_t i = 0; i < ObjectNode::getChildCount(); i++)
			static_cast<DrawableObject*>(ObjectNode::getChildren()[i].get())->draw(appliedMatrix);
	}
}

std::vector<std::shared_ptr<PipelineInstanceBase>> DrawableObject::getShadowInstances()
{
	if (isVisible())
		return _getShadowInstances(getMatrix());
	return std::vector<std::shared_ptr<PipelineInstanceBase>>();
}

std::vector<std::shared_ptr<PipelineInstanceBase>> DrawableObject::getShadowInstances(const float4x4& matrix)
{
	if (isVisible())
		return _getShadowInstances(XMMatrixMultiply(getMatrix(), matrix));
	return std::vector<std::shared_ptr<PipelineInstanceBase>>();
}

std::vector<std::shared_ptr<PipelineInstanceBase>> DrawableObject::_getShadowInstances(const float4x4 matrix)
{
	return std::vector<std::shared_ptr<PipelineInstanceBase>>();
}

DrawableObject::DrawableObject() { m_cbuffer_matrix.init(); }

void DrawableObject::VSBindMatrix(const float4x4& matrix, UINT register_slot)
{
	updateMatrixBuffer(matrix);
	m_cbuffer_matrix.bindVS(register_slot);
}

void DrawableObject::GSBindMatrix(const float4x4& matrix, UINT register_slot)
{
	updateMatrixBuffer(matrix);
	m_cbuffer_matrix.bindGS(register_slot);
}

void DrawableObject::PSBindMatrix(const float4x4& matrix, UINT register_slot)
{
	updateMatrixBuffer(matrix);
	m_cbuffer_matrix.bindPS(register_slot);
}

Microsoft::WRL::ComPtr<ID3D11Buffer> DrawableObject::getMatrixBuffer() { return m_cbuffer_matrix; }

bool DrawableObject::isVisible() const { return m_visible; }

void DrawableObject::setVisibility(bool state) { m_visible = state; }

DirectX::BoundingBox DrawableObject::getLocalBoundingBox() const
{
	DirectX::BoundingBox bb;
	DirectX::BoundingBox::CreateFromPoints(bb, getPosition(), getPosition());
	return bb;
}

void DrawableObject::updateMatrixBuffer(const float4x4& matrix)
{
	if (m_cbuffer_matrix.matWorld.Transpose() == matrix)
		return;
	m_cbuffer_matrix.matWorld = matrix.Transpose();
	m_cbuffer_matrix.matInvTraWorld = matrix.Invert(); // double transposes negates each other
	m_cbuffer_matrix.updateBuffer();
}