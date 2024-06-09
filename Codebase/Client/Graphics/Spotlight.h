#pragma once
#include "PipelineState.h"
#include "Camera.h"
#include "TextureRepository.h"

/* Buffer light struct used in the deferred step two shader */
struct SpotlightBufferData {
	float3 m_position;
	float m_radius = 0;
	float3 m_direction = float3(0, 0, 1);
	float m_angle = 0;
	float3 m_color = float3(1.f);
	float m_falloffPower = 1; // default linear
	float4x4 viewMat;
	float m_intensity = 0.f;
	float3 padding;

	static float calcIntensityFromRadius(float radius) {
		return pow(radius / 3.1953f, 4.f); // larger radius has greater intensity. Mapped to match brightness of attenuation 1/x^2.
	}
	static float calcRadiusFromIntensity(float intensity) {
		return pow(intensity, 0.25f) * 3.1953f; // greater intensities reaches further. Mapped to match brightness of attenuation 1/x^2.
	}
	float4 calcScreenUVRect(const float4x4& viewMat, const float4x4& projectionMat, float nearPlane)
	{
		// calc cone corners
		float3 pos = m_position;
		float r = m_radius;
		float3 vpos = float3::Transform(pos, viewMat);
		float3 vnormal = float3::TransformNormal(m_direction, viewMat);
		const size_t coneCornerCount = 5;
		std::vector<float3> coneCorners;
		coneCorners.reserve(coneCornerCount);
		coneCorners.push_back(vpos);
		float3 right = float3(1, 0, 0), up = float3(0, 0, 1);
		if (abs(vnormal.Dot(float3(0, 1, 0))) != 1.f)
		{
			right = vnormal.Cross(float3(0, 1, 0));
			right.Normalize();
			up = right.Cross(vnormal);
			up.Normalize();
		}
		float width = tan(m_angle) * r;
		coneCorners.push_back(vpos + vnormal * r + (right + up) * width);
		coneCorners.push_back(vpos + vnormal * r + (-right + up) * width);
		coneCorners.push_back(vpos + vnormal * r + (right - up) * width);
		coneCorners.push_back(vpos + vnormal * r + (-right - up) * width);

		DirectX::BoundingBox bb = calcBoundingBoxFromPoints(coneCorners);
		float3 corners[DirectX::BoundingBox::CORNER_COUNT];
		bb.GetCorners(corners);

		// transform corners to uv coords and get min and max coords
		float2 uvMin, uvMax;
		bool first = true;
		for (size_t i = 0; i < DirectX::BoundingBox::CORNER_COUNT; i++)
		{
			corners[i].z = max(corners[i].z, nearPlane * 1.1f);
			float4 hpos = float4::Transform(float4(corners[i].x, corners[i].y, corners[i].z, 1), projectionMat);
			hpos /= hpos.w;
			if (hpos.z <= 0)
				continue;
			float2 uv = float2(Map(hpos.x, -1, 1, 0, 1), 1 - Map(hpos.y, -1, 1, 0, 1));
			if (first)
			{
				first = false;
				uvMin = uv;
				uvMax = uv;
			}
			else
			{
				uvMin.x = min(uvMin.x, uv.x);
				uvMin.y = min(uvMin.y, uv.y);
				uvMax.x = max(uvMax.x, uv.x);
				uvMax.y = max(uvMax.y, uv.y);
			}
		}
		// set light UVRect
		float4 lightUVRect = float4(uvMin.x, uvMin.y, uvMax.x, uvMax.y);
		return float4(uvMin.x, uvMin.y, uvMax.x, uvMax.y);
	}
};

#define SPOTLIGHTBATCH_COUNT 64
/*
Light struct compressed into fixed array size.
Used in the deferred step two for spotligt rendering.
Optimizes draw calls for lights.
*/
struct SpotlightBufferBatch {
	int m_lightCount = 0;
	float3 m_padding; // padding for constant buffer (not used by anything)
	SpotlightBufferData m_lights[SPOTLIGHTBATCH_COUNT];
};

/* Lights draw request which the rendering system use to dynamicly add or remove lights frame from frame */
class DrawableSpotlight : public RenderBase {
public:
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srv_lightCookie;
	bool m_useVolymetricLight = false;
	bool m_useShadowMapping = false;
	Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_dsv_shadowMap;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srv_shadowMap;
	Camera m_camera;
	SpotlightBufferData m_data;

	std::vector<std::shared_ptr<PipelineInstanceBase>> m_renderingInstances;
};

/*
Handles light data and draw request to rendering system.
This is the preferred class to use when creating lights.
*/
class Spotlight
{
private:
	Resource<Texture> m_tex_lightCookie;
	std::shared_ptr<DrawableSpotlight> m_light = std::make_shared<DrawableSpotlight>();

	void createDSV(DirectX::XMINT2 size);

public:
	Spotlight();
	Spotlight(float3 position, float intensity, float3 color, float3 direction, float angle, float falloffPower);

	void setPosition(float3 position);
	float3 getPosition() const;

	void setRadius(float radius);
	float getRadius() const;

	void setIntensity(float intensity);
	float getIntensity() const;

	void setDirection(float3 direction);
	float3 getDirection() const;

	void setAngle(float angle);
	float getAngle() const;

	void setFalloffPower(float power);
	float getFalloffPower() const;

	void setColor(float3 color);
	float3 getColor() const;

	void setLightCookie(std::string textureName);

	void setVolymetricLight(bool state);
	bool getVolymetricLight() const;

	void enableShadowMapping(DirectX::XMINT2 depthViewSize = DirectX::XMINT2(1024, 1024));
	void disableShadowMapping();
	bool usingShadowMapping() const;

	void draw();

	void drawDebugLines(float3 color);
};

