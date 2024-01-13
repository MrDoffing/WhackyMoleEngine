#pragma once
#include "PipelineState.h"

#define LIGHTBATCH_COUNT 64 // 32 is optimal performance for 100 lights

/* Buffer light struct used in the deferred step two shader */
struct PointLightBufferData {
	float3 m_position;
	float m_radius = 0.f; // Cuts of light beyond radius. Radius is calculated by light intensity. 
	float3 m_color; // Diffuse color (specular depends on material metallicness) (ambient is always white)
	float m_intensity = 0.f; // how strong the light source is. (increases brightness and radius of light)

	static float calcIntensityFromRadius(float radius) {
		return pow(radius / 3.1953f, 4.f); // larger radius has greater intensity. Mapped to match brightness of attenuation 1/x^2.
	}
	static float calcRadiusFromIntensity(float intensity) {
		return pow(intensity, 0.25f) * 3.1953f; // greater intensities reaches further. Mapped to match brightness of attenuation 1/x^2.
	}
	float4 calcScreenUVRect(const float4x4& viewMat, const float4x4& projectionMat, float nearPlane) 
	{
		// calc sphere corners
		float3 pos = m_position;
		float r = m_radius;
		float3 vpos = float3::Transform(pos, viewMat);
		DirectX::BoundingBox bb(vpos, float3(1.f) * r);
		float3 corners[DirectX::BoundingBox::CORNER_COUNT];
		bb.GetCorners(corners);
		// transform corners to uv coords and get min and max coords
		float2 uvMin, uvMax;
		bool first = true;
		for (size_t i = 0; i < DirectX::BoundingBox::CORNER_COUNT; i++)
		{
			corners[i].z = max(corners[i].z, nearPlane*1.1f);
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

/* 
Light struct compressed into fixed array size. 
Used in the deferred step two for light rendering. 
Optimizes draw calls for lights.
*/
struct PointLightBufferBatch {
	int m_lightCount = 0;
	float3 m_padding; // padding for constant buffer (not used by anything)
	PointLightBufferData m_lights[LIGHTBATCH_COUNT];
};

/* Lights draw request which the rendering system use to dynamicly add or remove lights frame from frame */
class DrawablePointLight : public RenderBase {
public:
	PointLightBufferData m_data;
};

/* 
Handles light data and draw request to rendering system. 
This is the preferred class to use when creating lights.
*/
class PointLight
{
private:
	std::shared_ptr<DrawablePointLight> m_light = std::make_shared<DrawablePointLight>();
public:
	PointLight();
	PointLight(float3 position, float intensity, float3 color);

	void setPosition(float3 position);
	float3 getPosition() const;

	void setRadius(float radius);
	float getRadius() const;

	void setIntensity(float intensity);
	float getIntensity() const;

	void setColor(float3 color);
	float3 getColor() const;

	void draw();

	void drawDebugLines(float3 color);
};

