#include "Drawable.h"
#include "Renderer.h"

CubeBoundingBox DrawableObject::getBoundingBox() {
	CubeBoundingBox bb = getLocalBoundingBox();
	bb.transform(getMatrix());
	return bb;
}

void DrawableObject::drawShadow() {
	if (isVisible())
		_drawShadow(getMatrix());
}

void DrawableObject::drawShadow(const float4x4& matrix) {
	if (isVisible())
		_drawShadow(XMMatrixMultiply(getMatrix(), matrix));
}

void DrawableObject::draw() {
	if (isVisible())
		_draw(getMatrix());
}

void DrawableObject::draw(const float4x4& matrix) {
	if (isVisible())
		_draw(XMMatrixMultiply(getMatrix(), matrix));
}

DrawableObject::DrawableObject() { m_cbuffer_matrix.init(); }

void DrawableObject::VSBindMatrix(const float4x4& matrix, size_t register_slot) {
	updateMatrixBuffer(matrix);
	m_cbuffer_matrix.bindVS(register_slot);
}

void DrawableObject::GSBindMatrix(const float4x4& matrix, size_t register_slot) {
	updateMatrixBuffer(matrix);
	m_cbuffer_matrix.bindGS(register_slot);
}

void DrawableObject::PSBindMatrix(const float4x4& matrix, size_t register_slot) {
	updateMatrixBuffer(matrix);
	m_cbuffer_matrix.bindPS(register_slot);
}
Microsoft::WRL::ComPtr<ID3D11Buffer> DrawableObject::getMatrixBuffer() { return m_cbuffer_matrix; }
bool DrawableObject::isVisible() const { return m_visible; }
void DrawableObject::setVisibility(bool state) { m_visible = state; }
void DrawableObject::updateMatrixBuffer(const float4x4& matrix) {
	ModelMatrix data;
	data.matWorld = matrix.Transpose();
	data.matInvTraWorld = matrix.Invert(); // double transposes negates each other
	m_cbuffer_matrix.update(data);
}

// void Drawable::push() {
//
//}
//
// void Drawable::pushDraw() { push(); }
//
//
// void DrawableObject::draw() { _draw(m_drawMatrix); }
//
//
// void DrawableObject::pushDraw(const float4x4& matrix) {
//	m_drawMatrix = XMMatrixMultiply(getMatrix(), matrix);
//	Drawable::push();
//}
//
// void DrawableObject::pushDraw() {
//	m_drawMatrix = getMatrix();
//	Drawable::push();
//}
