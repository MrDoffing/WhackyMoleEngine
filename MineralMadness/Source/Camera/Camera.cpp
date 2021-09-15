#include "pch.h"
#include "Camera.h"

float4x4 Camera::getViewMatrix() const
{
	return XMMatrixLookToLH(getPosition(), getForward(), float3(0, 1, 0));
}

float4x4 Camera::getProjectionMatrix() const
{
	return m_cbuffer_camera.matProjection.Transpose();
}

float4x4 Camera::getPerspectiveMatrix() const
{
	return getViewMatrix() * getProjectionMatrix();
}

Microsoft::WRL::ComPtr<ID3D11Buffer> Camera::getCameraConstantBuffer()
{
	// update view matrix
	m_cbuffer_camera.matView = getViewMatrix().Transpose();
	m_cbuffer_camera.updateBuffer();
	// projection matrix doesn't need to be recalculated
	return m_cbuffer_camera;
}

float3 Camera::getForward() const
{
	float4x4 rotMat = getRotationMatrix();
	return float3::Transform(float3(0, 0, 1), rotMat);
}

float3 Camera::getUp() const
{
	float4x4 rotMat = getRotationMatrix();
	return float3::Transform(float3(0, 1, 0), rotMat);
}

float3 Camera::getRight() const
{
	float4x4 rotMat = getRotationMatrix();
	return float3::Transform(float3(1, 0, 0), rotMat);
}

void Camera::setPerspective(float fov, float aspectRatio, float nearplane, float farplane)
{
	m_fieldOfView = fov;
	m_aspectRatio = aspectRatio;
	m_nearPlane = nearplane;
	m_farPlane = farplane;
	m_cbuffer_camera.matProjection = Matrix::CreatePerspectiveFieldOfView(m_fieldOfView, m_aspectRatio, m_nearPlane, m_farPlane);
	m_cbuffer_camera.matProjection.Transpose();
}

void Camera::updateBuffer()
{
	m_cbuffer_camera.matView = getViewMatrix().Transpose();
	m_cbuffer_camera.updateBuffer();
}
