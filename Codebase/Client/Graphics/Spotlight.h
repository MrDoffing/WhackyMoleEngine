#pragma once
#include "PipelineState.h"


/* Buffer light struct used in the deferred step two shader */
struct SpotlightBufferData {
	float3 m_position;
	float m_radius = 0;
	float3 m_direction = float3(0, 0, 1);
	float m_angle = 0;
	float3 m_diffuseColor = float3(1.f);
	float m_falloffPower = 1; // default linear
	float3 m_specularColor = float3(0.5f);
	int useTexture = false;
	float4x4 viewMat;
};

#define SPOTLIGHTBATCH_COUNT 32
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
	SpotlightBufferData m_data;
};

/*
Handles light data and draw request to rendering system.
This is the preferred class to use when creating lights.
*/
class Spotlight
{
private:
	std::shared_ptr<DrawableSpotlight> m_light = std::make_shared<DrawableSpotlight>();
public:
	Spotlight();
	Spotlight(float3 position, float3 direction, float radius, float angle, float falloffPower, float3 diffuseColor, float3 specularColor);

	void setPosition(float3 position);
	float3 getPosition() const;

	void setRadius(float radius);
	float getRadius() const;

	void setDirection(float3 direction);
	float3 getDirection() const;

	void setAngle(float angle);
	float getAngle() const;

	void setFalloffPower(float power);
	float getFalloffPower() const;

	void setDiffuseColor(float3 color);
	float3 getDiffuseColor() const;

	void setSpecularColor(float3 color);
	float3 getSpecularColor() const;

	void setLightCookie(std::string textureName);

	void draw();
};

