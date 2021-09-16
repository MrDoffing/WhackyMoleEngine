#pragma once
#include "Transformation.h"
#include "SimpleDirectX.h"

class Camera : public Transformation
{
private:

	float m_fieldOfView = 0;
	float m_aspectRatio = 0;
	float m_nearPlane = 0;
	float m_farPlane = 0;
	float4x4 m_projMatrix;

	struct CameraBuffer {
		float4x4 matView, matProjection;
	};
	ConstantBuffer<CameraBuffer> m_cbuffer_camera;

private:
	float4x4 getViewMatrix() const;
	float4x4 getProjectionMatrix() const;
	float4x4 getPerspectiveMatrix() const;

public:
	Microsoft::WRL::ComPtr<ID3D11Buffer> getCameraConstantBuffer();

	float3 getForward() const;
	float3 getUp() const;
	float3 getRight() const;

	void setPerspective(float fov, float aspectRatio, float nearplane, float farplane);

	void updateBuffer();

	Camera();
};

