#include "pch.h"
#include "CullingTrees.h"

DirectX::ContainmentType FrustumPlanes::Contains(const DirectX::BoundingBox& boundingBox) const {
	return boundingBox.ContainedBy(
		m_planes[0], m_planes[1], m_planes[2], m_planes[3], m_planes[4], m_planes[5]);
}

DirectX::ContainmentType FrustumPlanes::Contains(const DirectX::BoundingFrustum& boundingFrustum) const {
	return boundingFrustum.ContainedBy(
		m_planes[0], m_planes[1], m_planes[2], m_planes[3], m_planes[4], m_planes[5]);
}

DirectX::ContainmentType FrustumPlanes::Contains(
	const DirectX::BoundingOrientedBox& boundingOrientedBox) const {
	return boundingOrientedBox.ContainedBy(
		m_planes[0], m_planes[1], m_planes[2], m_planes[3], m_planes[4], m_planes[5]);
}

DirectX::ContainmentType FrustumPlanes::Contains(const DirectX::BoundingSphere& boundingSphere) const {
	return boundingSphere.ContainedBy(
		m_planes[0], m_planes[1], m_planes[2], m_planes[3], m_planes[4], m_planes[5]);
}

void FrustumPlanes::Transform(const float4x4& matrix) {
	for (size_t i = 0; i < PlaneCount; i++)
		m_planes[i] = DirectX::XMPlaneNormalize(XMPlaneTransform(m_planes[i], matrix.Invert().Transpose()));
}

FrustumPlanes::FrustumPlanes(const DirectX::BoundingFrustum& frustum) {
	DirectX::XMVECTOR vecs[PlaneCount];
	frustum.GetPlanes(&vecs[0], &vecs[1], &vecs[2], &vecs[3], &vecs[4], &vecs[5]);
	for (size_t i = 0; i < PlaneCount; i++)
		m_planes[i] = vecs[i];
}

FrustumPlanes::FrustumPlanes() {}