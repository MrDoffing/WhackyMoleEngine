#pragma once
#include "PipelineState.h"

#define LIGHTBATCH_COUNT 32 // 32 is optimal performance for 100 lights

/* Buffer light struct used in the deferred step two shader */
struct LightBufferData {
	float3 m_position;
	float m_radius = 0;
	float4 m_diffuseColor = float4(1.f);
	float4 m_specularColor = float4(0.5f);
};

/* 
Light struct compressed into fixed array size. 
Used in the deferred step two for light rendering. 
Optimizes draw calls for lights.
*/
struct LightBufferBatch {
	int m_lightCount = 0;
	float3 m_padding; // padding for constant buffer (not used by anything)
	LightBufferData m_lights[LIGHTBATCH_COUNT];
};

/* Lights draw request which the rendering system use to dynamicly add or remove lights frame from frame */
class DrawableLight : public RenderBase {
public:
	LightBufferData m_data;
};

/* 
Handles light data and draw request to rendering system. 
This is the preferred class to use when creating lights.
*/
class Light
{
private:
	std::shared_ptr<DrawableLight> m_light = std::make_shared<DrawableLight>();
public:
	void setPosition(float3 position);
	float3 getPosition() const;

	void setRadius(float radius);
	float getRadius() const;

	void setDiffuseColor(float3 color);
	float3 getDiffuseColor() const;

	void setSpecularColor(float3 color);
	float3 getSpecularColor() const;

	void draw();
};

