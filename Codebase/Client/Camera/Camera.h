#pragma once
#include "Transformation.h"
#include "SimpleDirectX.h"

/* Common camera class. Manages camera data (position, rotation, projection) used for 3D rendering */
class Camera : public Transformation
{
public:
	struct ProjectionProperties {
		float m_fieldOfView = 0;
		float m_aspectRatio = 0;
		float m_nearPlane = 0;
		float m_farPlane = 0;
	};
private:
	// Projection Properties
	ProjectionProperties m_properties;

	// Constant Buffers
	struct CameraMatricesBuffer {
		float4x4 matView, matProjection, matViewProjection;
	};
	ConstantBuffer<CameraMatricesBuffer> m_cbuffer_matrices;
	struct CameraPropertiesBuffer {
		float4 position, forward, up, right;
	};
	ConstantBuffer<CameraPropertiesBuffer> m_cbuffer_properties;

private:
	float4x4 getViewMatrix() const;
	float4x4 getProjectionMatrix() const;
	/* Returns view matrix multiplied with the projection matrix */
	float4x4 getPerspectiveMatrix() const;

public:
	/* Get constant buffer containing view and projection matrices */
	Microsoft::WRL::ComPtr<ID3D11Buffer> getConstantBuffer_CameraMatrices();
	/* Get constant buffer containing camera position, forward, up and right vectors */
	Microsoft::WRL::ComPtr<ID3D11Buffer> getConstantBuffer_CameraProperties();

	/* get camera's forward direction */
	float3 getForward() const;
	/* get camera's up direction */
	float3 getUp() const;
	/* get camera's right direction */
	float3 getRight() const;

	/* Setup projection properties */
	void setProjection(float fov, float aspectRatio, float nearplane, float farplane);
	ProjectionProperties& projectionProperties();

	/* Update all cameras buffers */
	void updateBuffers();
	/* Initilizes buffer resources */
	void init();

	/* Displays editable properties for camera through imgui widgets */
	void imgui_properties();

	Camera();
};

