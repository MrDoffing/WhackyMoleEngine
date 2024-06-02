#include "LightRendering.hlsli"
#include "IntersectionTests.hlsli"

#ifndef __VOLUMETRIC_LIGHTING_HLSLI__
#define __VOLUMETRIC_LIGHTING_HLSLI__

float sampleRadianceOnPoint_pointLight(float x, float y, float lightRadius, float attenuationFactor) {
	float distToOrigin = length(float2(x, y));
	float normDist = distToOrigin / lightRadius;
	float radiance = exp(-normDist * attenuationFactor) * (1.f - normDist);
	return radiance;
}

float sampleRadianceOnPoint_spotlight(float3 pos, Spotlight light, float attenuationFactor) {
	float3 lightToPos = pos - light.position;
	float distToOrigin = length(lightToPos);
	float normDist = saturate(distToOrigin / light.radius);
	float radiance = exp(-normDist * attenuationFactor) * (1.f - normDist);
	// Spotlight falloff
	float p_angle = acos(dot(lightToPos / distToOrigin, light.direction));
	float angleFalloff = saturate(1.f - pow(abs(p_angle / light.angle), light.falloffPower)); // smooth light
	radiance *= angleFalloff;
	return radiance;
}

/* VOLUMETRIC VOLUME TESTS */

bool intersectSphere_volumetric(float3 rayPoint, float3 rayDir, float3 spherePoint, float sphereRadius, out float2 t)
{
	if (sphereIntersection(rayPoint, rayDir, spherePoint, sphereRadius, t))
	{
		if (length(rayPoint - spherePoint) < sphereRadius) // inside sphere
		{
			t.x = 0; // viewpoint is smallest t which is zero
			return true;
		}
		else // outside sphere
		{
			if (t.y < 0)
				return false; // sphere is behind
			else
				return true; // sphere is infront
		}
	}
	else
		return false;
}

bool spotlightIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, float coneRadius, float4x4 viewMat, out float2 t)
{
	t = float2(0, 0);

	int tCount = 0;
	float validTs[4];

	float2 sphereT = float2(0, 0);
	if (sphereIntersection(rayPos, rayDir, conePos, coneRadius, sphereT)) {
		float3 txP = rayPos + rayDir * sphereT.x - conePos;
		float3 tyP = rayPos + rayDir * sphereT.y - conePos;
		bool txValid = (acos(dot(normalize(txP), coneDir)) < coneAngle);
		bool tyValid = (acos(dot(normalize(tyP), coneDir)) < coneAngle);
		if (txValid)
			validTs[tCount++] = sphereT.x;
		if (tyValid)
			validTs[tCount++] = sphereT.y;
	}
	else {
		return false;
	}

	float2 coneT = float2(0, 0);
	if (coneIntersection(rayPos, rayDir, conePos, viewMat, coneAngle, coneT)) {
		float3 txP = rayPos + rayDir * coneT.x - conePos;
		float3 tyP = rayPos + rayDir * coneT.y - conePos;
		bool txValid = (dot(txP, coneDir) > 0 && length(txP) < coneRadius);
		bool tyValid = (dot(tyP, coneDir) > 0 && length(tyP) < coneRadius);
		if (txValid)
			validTs[tCount++] = coneT.x;
		if (tyValid)
			validTs[tCount++] = coneT.y;
	}

	if (tCount >= 2) {
		t.x = min(validTs[0], validTs[1]);
		t.x = max(t.x, 0);
		t.y = max(validTs[0], validTs[1]);
	}
	else
		return false;

	return true;
}

#endif // __VOLUMETRIC_LIGHTING_HLSLI__