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

cbuffer SSAOKernels : register(b3)
{
    float3 kernels[16];
}

Texture2D tex_maps[6] : register(t0);
SamplerState smp;

#define HalfPI 1.570796327f

float3 lighting(PointLight light, float3 pos, float3 albedo, float3 normal, float4 specularReflectionAndIntensity, float3 toCam)
{
    float3 toLight = light.position - pos;
    float toLightDistance = length(toLight);
    toLight /= toLightDistance; // normalize

    // distance
    float distanceFactor = saturate(toLightDistance / light.radius);
    //distanceFactor = 1 - distanceFactor * distanceFactor;
    distanceFactor = 1 - sqrt(sin(distanceFactor * HalfPI)); // light falloff (attenuation)
    
    // diffuse
    float3 diffuseColor = light.diffuseColor.rgb;
    float diffuseFactor = saturate(dot(toLight, normal));

    // specular
    float3 specularColor = light.specularColor.rgb;
    float3 specularFactor = 0;
    if (diffuseFactor > 0)
    {
        float3 reflectedLight = reflect(-toLight, normal);
        specularFactor = saturate(dot(reflectedLight, toCam)); // Falloff
        specularFactor = pow(specularFactor, specularReflectionAndIntensity.w * 256); // Clamp
    }
    
    // lighting (diffuse and specular)
    float3 col = float3(0, 0, 0);
    col += albedo * diffuseColor * diffuseFactor; // diffuse
    col += specularColor * specularReflectionAndIntensity.rgb * specularFactor; //specular
    col *= distanceFactor;
    return col;
}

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

static float scatteringProp = 0.075f; // 0.075f
static float absorbptionCoefficient = 0.5f;
static float absorbptionCoefficient_light = 8.f; // 8.f

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;

	// deferred maps
    //float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    //float3 vnormal = tex_maps[1].Sample(smp, uv).xyz; // view space
    //float4 specular = tex_maps[2].Sample(smp, uv);
    //float4 emission = tex_maps[3].Sample(smp, uv);
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz; // view space
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently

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
            
            int samples = 6;
            rayPos = rayDir * t.x;
            float3 rayStep = rayDir * (t.y - t.x) / (samples - 1);
            //float3 rayStep = vpos / (samples - 1);
            float stepLength = length(rayStep);
            for (int s = 0; s < samples; s++)
            {
                float3 volLight = cb_lights[i].diffuseColor.rgb;
                float lightDistNorm = saturate(length(cb_lights[i].position - rayPos) / cb_lights[i].radius);
                float scatteringPropNorm = saturate(length(rayPos) * scatteringProp / cb_lights[i].radius);
                volLight *= exp(-lightDistNorm * absorbptionCoefficient_light) * (1 - lightDistNorm); // amount that reaches ray point
                volLight *= 1.f - exp(-scatteringPropNorm * absorbptionCoefficient_light) * (1 - scatteringPropNorm); // amount that scatters from fog
                volLight *= exp(-length(rayPos) * 0.3f); // amount that reaches eye
                volumetricFogCol += volLight * stepLength;
            
                rayPos += rayStep;
            }
        }
    }
    float3 col = volumetricFogCol * 1;
    return float4(col, 1.0f);
}