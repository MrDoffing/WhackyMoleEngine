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
		float4x4 matView, matProjection, matViewProjection, matInverseProjection;
	};
	ConstantBuffer<CameraMatricesBuffer> m_cbuffer_matrices;
	struct CameraPropertiesBuffer {
		float4 position, forward, up, right;
	};
	ConstantBuffer<CameraPropertiesBuffer> m_cbuffer_properties;
	ConstantBuffer<ProjectionProperties> m_cbuffer_projectionProperties;

	// Camera shake variables
	float m_shakeDuration = 0;
	float m_shakeIntensity = 0;
	float m_shakeFade		= 0;
	float3 m_shake = float3(0,0,0);

private:

public:
	float4x4 getViewMatrix() const;
	float4x4 getProjectionMatrix() const;
	/* Returns view matrix multiplied with the projection matrix */
	float4x4 getPerspectiveMatrix() const;

	DirectX::BoundingFrustum getBoundingFrustum() const;
	/* Interpolates frustum edges by the screen coordinate and returns the resulting normalized vector. Parameter 'screenCoord' shall be normalized between [0, 1]. */
	float3 getPickingVector(float2 screenCoords) const;

	/* 
	Returns true if points is withing frustum boundaries. 
	Out parameter 'hPos' returns homogenous screen position if point is infront of camera.
	*/
	bool isPointInsideFrustum(float3 worldPosition, float4& hPos) const;

	/*
	* Calculates the screen uv from a world position.
	* Return true if within frustum.
	* ScreenUV is within [0, 1].
	*/
	bool getScreenUVFromWorldPosition(float3 worldPosition, float2& screenUV);

	/* 
	Returns normalized uv screen coordinate from world position that is outside the frustum.
	In parameter 'edgeOffset' specifies offset from edge of screen. ( [0, 1], 0=no offset )
	Out paremeter 'angle' returns angle of uv coordinate.
	*/
	float2 getScreenEdgeCoordinateFromWorldPosition(float3 position, float edgeOffset, float& angle);

	/* Get constant buffer containing view and projection matrices */
	Microsoft::WRL::ComPtr<ID3D11Buffer> getConstantBuffer_CameraMatrices();
	/* Get constant buffer containing camera position, forward, up and right vectors */
	Microsoft::WRL::ComPtr<ID3D11Buffer> getConstantBuffer_CameraProperties();
	/* Get constant buffer containing fov, aspectRatio, near- and far plane */
	Microsoft::WRL::ComPtr<ID3D11Buffer> getConstantBuffer_CameraProjectionProperties();

	/* Setup projection properties */
	void setProjection(float fov, float aspectRatio, float nearplane, float farplane);
	ProjectionProperties& projectionProperties();

	/* Update */
	void update(double dt);

	/* Update all cameras buffers */
	void updateBuffers();

	/* Update camera shaking */
	void updateShake(double dt);

	/* Single call to initialise a camera shake */
	void shake(float magnitude, float duration);
	

	/* Initilizes buffer resources */
	void init();

	/* Displays editable properties for camera through imgui widgets */
	void imgui_properties();

	Camera();
};

