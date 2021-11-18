#include "pch.h"
#include "Camera.h"
#include "ErrorLogger.h"
#include "Graphics.h"

float4x4 Camera::getViewMatrix() const
{
	return XMMatrixLookToLH(getPosition() + m_shake, getForward(), float3(0, 1, 0));
}

float4x4 Camera::getProjectionMatrix() const
{
	return DirectX::XMMatrixPerspectiveFovLH(m_properties.m_fieldOfView, m_properties.m_aspectRatio, m_properties.m_nearPlane, m_properties.m_farPlane);
}

float4x4 Camera::getPerspectiveMatrix() const
{
	return getViewMatrix() * getProjectionMatrix();
}

DirectX::BoundingFrustum Camera::getBoundingFrustum() const
{
	float height = tan(m_properties.m_fieldOfView / 2.f);
	float width = height * m_properties.m_aspectRatio;
	DirectX::BoundingFrustum bf(getPosition() + m_shake, ToQuaternion(getRotation()), width, -width, height, -height, m_properties.m_nearPlane, m_properties.m_farPlane);
	return bf;
}

float3 Camera::getPickingVector(float2 screenCoords) const
{
	float3 points[DirectX::BoundingFrustum::CORNER_COUNT];
	getBoundingFrustum().GetCorners(points);
	float3 origin = getPosition();
	float3 topLeft = points[0] - origin;
	float3 topRight = points[1] - origin;
	float3 bottomLeft = points[3] - origin;
	float3 bottomRight = points[2] - origin;
	float3 topLerp = Lerp(topLeft, topRight, screenCoords.x);
	float3 bottomLerp = Lerp(bottomLeft, bottomRight, screenCoords.x);
	float3 middleLerp = Lerp(topLerp, bottomLerp, screenCoords.y);
	middleLerp.Normalize();
	return middleLerp;
}

float2 Camera::getScreenCoordinateFromWorldPosition(float3 position, float edgeOffset, bool* insideFrustum)
{
	float4x4 viewMat = Graphics::getInstance()->getActiveCamera().getViewMatrix();
	float4x4 perspectiveMat = Graphics::getInstance()->getActiveCamera().getPerspectiveMatrix();
	Camera::ProjectionProperties camProperties = Graphics::getInstance()->getActiveCamera().projectionProperties();
	
	float4 hPos = float4::Transform(float4(position.x, position.y, position.z, 1), perspectiveMat);
	if (hPos.w > 0 && (hPos /= hPos.w).w && hPos.x > -1 && hPos.x < 1 && hPos.y > -1 && hPos.y < 1) // hpos.w > 0 (if in front of camera), (hPos /= hPos.w).w (divide in 'if' statement, always returns true)
	{
		// coords is within screen space
		// calc uv coord
		float2 uv = float2(Map(hPos.x, -1, 1, 0, 1), 1 - Map(hPos.y, -1, 1, 0, 1)); // transform [-1, 1] -> [0, 1]
		if (insideFrustum != nullptr)
			*insideFrustum = true;
		return uv;
	}
	else
	{
		// coords are outside screen space.
		// calc closest screen space coord.
		float3 vPos = float3::Transform(position, viewMat); // transform to view space
		float2 point = float2(vPos.x, vPos.y); // remove z axis
		point.Normalize(); // normalize xy space
		float angle = (point.y > 0 ? acos(point.x) : -acos(point.x)); // angle from camera
		float2 uv = float2(cos(angle), sin(angle)); // circular position
		float2 offset = float2(1.f) * edgeOffset;
		float2 screenSize = float2(camProperties.m_aspectRatio, 1.f) - offset;
		float2 t_f2 = screenSize / float2(abs(uv.x), abs(uv.y)); // calc screen edge intersection
		float tmin = min(t_f2.x, t_f2.y); // take closest intersection
		uv *= tmin; // set intersection point
		uv.x /= camProperties.m_aspectRatio; // normalize to screen space
		uv = float2(Map(uv.x, -1, 1, 0, 1), 1 - Map(uv.y, -1, 1, 0, 1)); // Map [-1, 1] -> [0, 1]
		if (insideFrustum != nullptr)
			*insideFrustum = false;
		return uv;
	}
}

Microsoft::WRL::ComPtr<ID3D11Buffer> Camera::getConstantBuffer_CameraMatrices()
{
	return m_cbuffer_matrices;
}

Microsoft::WRL::ComPtr<ID3D11Buffer> Camera::getConstantBuffer_CameraProperties()
{
	return m_cbuffer_properties;
}

Microsoft::WRL::ComPtr<ID3D11Buffer> Camera::getConstantBuffer_CameraProjectionProperties()
{
	return m_cbuffer_projectionProperties;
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
	m_cbuffer_matrices.matInverseProjection = projection.Invert().Transpose();
	m_cbuffer_matrices.updateBuffer();

	// properties buffer
	float3 forward = getForward(), up = getUp(), right = getRight();
	m_cbuffer_properties.position = float4(getPosition().x, getPosition().y, getPosition().z, 0);
	m_cbuffer_properties.forward = float4(forward.x, forward.y, forward.z, 0);
	m_cbuffer_properties.up = float4(up.x, up.y, up.z, 0);
	m_cbuffer_properties.right = float4(right.x, right.y, right.z, 0);
	m_cbuffer_properties.updateBuffer();

	m_cbuffer_projectionProperties.m_fieldOfView = m_properties.m_fieldOfView;
	m_cbuffer_projectionProperties.m_aspectRatio = m_properties.m_aspectRatio;
	m_cbuffer_projectionProperties.m_nearPlane = m_properties.m_nearPlane;
	m_cbuffer_projectionProperties.m_farPlane = m_properties.m_farPlane;
	m_cbuffer_projectionProperties.updateBuffer();
}

void Camera::shake(float intensity, float duration)
{
	m_shakeIntensity = intensity;
	m_shakeDuration = duration;
	m_shakeFade = 1;
}

void Camera::updateShake(double dt)
{
	if (m_shakeDuration > 0)
	{
		m_shake.x = cos(m_shakeDuration * 100) * m_shakeFade * m_shakeIntensity;
		m_shake.y = sin(m_shakeDuration * 100) * m_shakeFade * m_shakeIntensity;

		m_shakeDuration -= (float)dt;
		m_shakeFade = m_shakeDuration * 0.9f;
	}
}

void Camera::update(double dt)
{
	updateShake(dt);
	updateBuffers();
}

void Camera::init()
{
	m_cbuffer_matrices.init();
	m_cbuffer_properties.init();
	m_cbuffer_projectionProperties.init();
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
