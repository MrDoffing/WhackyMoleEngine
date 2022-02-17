struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

#define LIGHT_COUNT 32
struct PointLight
{
    float3 position;
    float radius;
    float4 diffuseColor;
    float4 specularColor;
};
cbuffer LightData : register(b2)
{
    int cb_light_count;
    int3 cb_padding;
    PointLight cb_lights[LIGHT_COUNT];
}

cbuffer VolymetricLightSettings : register(b3)
{
    int cb_vls_pointlight_samples;
    int cb_vls_spotlight_samples;
    float cb_vls_pointlight_fogIntensity;
    float cb_vls_spotlight_fogIntensity;
    float cb_vls_absorbptionCoefficient_toEye;
    float cb_vls_pointlight_absorbptionCoefficient;
    float cb_vls_spotlight_absorbptionCoefficient;
    float cb_vls_scatteringDeltaDistance;
    float4 cb_vls_fogColor;
};

Texture2D tex_maps[6] : register(t0);
SamplerState smp;

// Source: https://viclw17.github.io/2018/07/16/raytracing-ray-sphere-intersection/ 
bool intersectSphere(float3 rayPoint, float3 rayDir, float3 spherePoint, float sphereRadius, out float2 t)
{
    t = float2(0, 0);
    
    float3 sphereToRay = rayPoint - spherePoint;
    float a = dot(rayDir, rayDir);
    float b = 2 * dot(rayDir, sphereToRay);
    float c = dot(sphereToRay, sphereToRay) - sphereRadius * sphereRadius;
    
    float det = b * b - 4 * a * c;
    if (det < 0)
        return false;
    
    float t1 = (-b + sqrt(det)) / (2 * a);
    float t2 = (-b - sqrt(det)) / (2 * a);
    t.x = min(t1, t2);
    t.y = max(t1, t2);
    return true;
}

bool intersectSphere_volumetric(float3 rayPoint, float3 rayDir, float3 spherePoint, float sphereRadius, out float2 t)
{
    if (intersectSphere(rayPoint, rayDir, spherePoint, sphereRadius, t))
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

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz; // view space

    float distanceToCam = length(vpos);
    
    float3 toCam = normalize(-vpos.xyz);
    //albedo *= 2;
    float3 volumetricFogCol = float3(0, 0, 0);
    for (int i = 0; i < cb_light_count; i++)
    {
        float3 rayPos = float3(0, 0, 0);
        float3 rayDir = normalize(-toCam);
        
        float2 t = float2(0, 0);
        if (intersectSphere_volumetric(rayPos, rayDir, cb_lights[i].position, cb_lights[i].radius, t) && t.x < distanceToCam)
        {
            t.y = min(distanceToCam, t.y);
            
            int samples = cb_vls_pointlight_samples;
            rayPos = rayDir * t.x;
            float3 rayStep = rayDir * (t.y - t.x) / (samples - 1);
            float stepLength = length(rayStep);
            for (int s = 0; s < samples; s++)
            {
                float3 volLight = cb_lights[i].diffuseColor.rgb;
                float lightDistNorm = saturate(length(cb_lights[i].position - rayPos) / cb_lights[i].radius);
                float scatteringPropNorm = saturate(length(rayPos) * cb_vls_scatteringDeltaDistance / cb_lights[i].radius);
                volLight *= exp(-lightDistNorm * cb_vls_pointlight_absorbptionCoefficient) * (1 - lightDistNorm); // amount that reaches ray point
                volLight *= 1.f - exp(-scatteringPropNorm * cb_vls_pointlight_absorbptionCoefficient) * (1 - scatteringPropNorm); // amount that scatters from fog
                volLight *= exp(-length(rayPos) * cb_vls_absorbptionCoefficient_toEye); // amount that reaches eye
                volumetricFogCol += volLight * stepLength;
            
                rayPos += rayStep;
            }
        }
    }
    float3 col = volumetricFogCol * cb_vls_pointlight_fogIntensity;
    return float4(col, 1.0f);
}