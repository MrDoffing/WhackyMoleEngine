#ifndef __COMMON_HLSLI__
#define __COMMON_HLSLI__

struct CameraProperties
{
	float4 position;
	float4 forward;
	float4 up;
	float4 right;
};

struct FrustumProperties
{
    float fieldOfView;
    float aspectRatio;
    float nearPlane;
    float farPlane;
};

struct CameraMatrices
{
	float4x4 viewMatrix;
	float4x4 projMatrix;
	float4x4 viewProjMatrix;
	float4x4 invProjMatrix;
};

struct ObjectMatrices
{
	float4x4 worldMatrix;
	float4x4 worldInvTransMatrix;
};

float linearizeDepth(float depth, FrustumProperties frustum)
{
	float n = frustum.nearPlane; // camera z near
	float f = frustum.farPlane; // camera z far    
	return (f * n) / (f + depth * (n - f));
}

// Note: Almost every shader needs this so placing it here.
struct VolymetricLightSettings
{
	int pointlight_samples;
	int spotlight_samples;
	float pointlight_fogIntensity;
	float spotlight_fogIntensity;
	float absorbptionCoefficient_toEye;
	float pointlight_absorbptionCoefficient;
	float spotlight_absorbptionCoefficient;
	float scatteringDeltaDistance;
	float4 fogColor;
};

struct GlobalBuffer	// b13
{
    float time;
    float mapHeight;
    float2 padding;    
    float4 test; // good to use with prototyping through ImGui tab
};

#endif // __COMMON_HLSLI__