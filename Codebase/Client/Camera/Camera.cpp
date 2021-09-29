#include "pch.h"
#include "Camera.h"
#include "ErrorLogger.h"

float4x4 Camera::getViewMatrix() const
{
	return XMMatrixLookToLH(getPosition(), getForward(), float3(0, 1, 0));
}

float4x4 Camera::getProjectionMatrix() const
{
	return DirectX::XMMatrixPerspectiveFovLH(m_properties.m_fieldOfView, m_properties.m_aspectRatio, m_properties.m_nearPlane, m_properties.m_farPlane);
}

float4x4 Camera::getPerspectiveMatrix() const
{
	return getViewMatrix() * getProjectionMatrix();
}

Microsoft::WRL::ComPtr<ID3D11Buffer> Camera::getConstantBuffer_CameraMatrices()
{
	return m_cbuffer_matrices;
}

Microsoft::WRL::ComPtr<ID3D11Buffer> Camera::getConstantBuffer_CameraProperties()
{
	return m_cbuffer_properties;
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

void Camera::setProjection(float fov, float aspectRatio, float nearplane, float farplane)
{
	m_properties.m_fieldOfView = fov;
	m_properties.m_aspectRatio = aspectRatio;
	m_properties.m_nearPlane = nearplane;
	m_properties.m_farPlane = farplane;
}

Camera::ProjectionProperties& Camera::projectionProperties()
{
	return m_properties;
}

void Camera::updateBuffers()
{
	// matrices buffer
	float4x4 view = getViewMatrix();
	float4x4 projection = getProjectionMatrix();
	m_cbuffer_matrices.matView = view.Transpose();
	m_cbuffer_matrices.matProjection = projection.Transpose();
	m_cbuffer_matrices.matViewProjection = (view * projection).Transpose();
	m_cbuffer_matrices.updateBuffer();

	// properties buffer
	float3 forward = getForward(), up = getUp(), right = getRight();
	m_cbuffer_properties.position = float4(getPosition().x, getPosition().y, getPosition().z, 0);
	m_cbuffer_properties.forward = float4(forward.x, forward.y, forward.z, 0);
	m_cbuffer_properties.up = float4(up.x, up.y, up.z, 0);
	m_cbuffer_properties.right = float4(right.x, right.y, right.z, 0);
	m_cbuffer_properties.updateBuffer();
}

void Camera::init()
{
	m_cbuffer_matrices.init();
	m_cbuffer_properties.init();
}

void Camera::imgui_properties()
{
	Transformation::imgui_properties(false, false, true);
	if (ImGui::TreeNode("Projection Properties"))
	{
		ImGui::PushItemWidth(100);
		ImGui::SliderAngle("Field Of View", &m_properties.m_fieldOfView, 1.f, 179.f);
		ImGui::InputFloat("Aspect Ratio", &m_properties.m_aspectRatio);
		if (ImGui::InputFloat("Near Plane", &m_properties.m_nearPlane, 0, 0, 10))
			m_properties.m_nearPlane = max(m_properties.m_nearPlane, 0.00000001f);
		if (ImGui::InputFloat("Far Plane", &m_properties.m_farPlane))
			m_properties.m_farPlane = max(m_properties.m_farPlane, 0.00000001f);
		ImGui::TreePop();
		ImGui::PopItemWidth();
	}
}

Camera::Camera() { }
