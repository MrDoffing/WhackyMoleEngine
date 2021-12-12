struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

#define SPOTLIGHTBATCH_COUNT 64
struct Spotlight
{
    float3 position;
    float radius;
    float3 direction;
    float angle;
    float3 diffuseColor;
    float falloffPower;
    float3 specularColor;
    int useTexture;
    float4x4 viewMat;
};
cbuffer LightData : register(b2)
{
    Spotlight cb_light;
}
cbuffer camBuffer : register(b4)
{
    float4x4 cb_viewMatrix; // in world space (cannot use in this shader)
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};
cbuffer ProjectionProperties : register(b5)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};

cbuffer VolymetricLightSettings : register(b3)
{
    int cb_volymetricSamples;
    float cb_fogIntensity;
    float2 cb_padding_VolymetricLightSettings;
};

Texture2D tex_maps[5] : register(t0);
Texture2D tex_shadow : register(t11);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f
#define SHADOW_BIAS 0.00f

float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

float planeIntersection(float3 rayPos, float3 rayDir, float3 planePos, float3 planeDir)
{
    float nl = dot(planeDir, rayDir);
    float t = 0;
    if (nl != 0)
        t = dot(planePos - rayPos, planeDir) / nl;
    return t;
}

bool coneIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, out float2 t)
{
    bool intersection = false;
    t = 0;
    float cos2a = pow(cos(coneAngle), 2);
    float3 CO = rayPos - conePos;
    
    float a = pow(dot(rayDir, coneDir), 2) - cos2a;
    float b = 2 * (dot(rayDir, coneDir) * dot(CO, coneDir) - dot(rayDir, CO) * cos2a);
    float c = pow(dot(CO, coneDir), 2) - dot(CO, CO) * cos2a;
    float delta = b * b - 4 * a * c;
    if (delta > 0) // if ray intersection
    {
        float sqrtDelta = sqrt(delta);
        float t1 = (-b - sqrtDelta) / (2 * a);
        float t2 = (-b + sqrtDelta) / (2 * a);
        t = float2(t1, t2);
        intersection = true; // hit
    }
    return intersection;
}

bool spotlightIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, float coneRadius, out float2 t)
{
    bool intersected = false;
    t = float2(0, 0);
    float2 coneT = float2(0, 0);
    if (coneIntersection(rayPos, rayDir, conePos, coneDir, coneAngle, coneT))
    {
        intersected = true;
        float ctmin = min(coneT.x, coneT.y);
        float ctmax = max(coneT.x, coneT.y);
        bool ctminValid = (dot(rayPos + ctmin * rayDir - conePos, coneDir) > 0) && (dot(rayPos + ctmin * rayDir - conePos, coneDir) < coneRadius); // t is within cone
        bool ctmaxValid = (dot(rayPos + ctmax * rayDir - conePos, coneDir) > 0) && (dot(rayPos + ctmax * rayDir - conePos, coneDir) < coneRadius); // t is within cone
        if (ctminValid && ctmaxValid) // if both are valid then ray cannot intersect plane
        {
            if (ctmin > 0)
                t = float2(ctmin, ctmax); // both points infront
            else if (ctmax > 0)
                t = float2(0, ctmax); // points inbetween
            else
                intersected = false; // both points behind
        }
        else if (ctminValid || ctmaxValid) // if only one is valid then ray must intersect plane
        {
            float planeT = planeIntersection(rayPos, rayDir, conePos + coneDir * coneRadius, coneDir);
            float validCT = (ctminValid ? ctmin : ctmax);
            ctmin = min(validCT, planeT);
            ctmax = max(validCT, planeT);
            if (ctmin > 0)
                t = float2(ctmin, ctmax); // both points infront
            else if (ctmax > 0)
                t = float2(0, ctmax); // points inbetween
            else
                intersected = false; // both points behind
        }
    }
    return intersected;
}

#define G_SCATTERING 0.5f
float ComputeScattering(float lightDotView)
{
    float result = 1.0f - G_SCATTERING * G_SCATTERING;
    result /= (4.0f * 3.1415f * pow(1.0f + G_SCATTERING * G_SCATTERING - (2.0f * G_SCATTERING) * lightDotView, 1.5f));
    return result;
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
	// deferred maps
    //float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    //float3 vnormal = tex_maps[1].Sample(smp, uv).xyz;
    //float4 specular = tex_maps[2].Sample(smp, uv);
    //float4 emission = tex_maps[3].Sample(smp, uv);
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz;
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently

    float3 toCam = normalize(-vpos.xyz);

    float3 col = float3(0, 0, 0);
    Spotlight light = cb_light;
    
    float4x4 ditherPattern =
    {
        float4(0.0f, 0.5f, 0.125f, 0.625f),
        float4(0.75f, 0.22f, 0.875f, 0.375f),
        float4(0.1875f, 0.6875f, 0.0625f, 0.5625),
        float4(0.9375f, 0.4375f, 0.8125f, 0.3125),
    };

    float2 t = float2(0, 0);
    if (spotlightIntersection(float3(0, 0, 0), -toCam, light.position, light.direction, light.angle, light.radius, t))
    {
        float depth = length(vpos); // t to background surface
        float tmin = min(t.x, t.y);
        float tmax = max(t.x, t.y);
        if (tmin < depth)
        {
            if (tmax > depth)
                tmax = depth;
            float width = abs(tmax - tmin);
                
            float3 pBegin = -toCam * tmin;
            float3 pEnd = -toCam * tmax;
            float3 rayCurrPos = pBegin;
            int samples = cb_volymetricSamples;
            float3 step = (pEnd - pBegin) / samples;
            float fogSum = 0;
            [unroll(30)]
            for (int j = 0; j < samples; j++)
            {
                //float f = (float) j / (samples - 1);
                //float3 p = lerp(pBegin, pEnd, f);
                float3 p = rayCurrPos;
                
                float3 lightViewPos = mul(float4(p, 1), light.viewMat).xyz; // view position
                float4 shadowMapPosH = mul(float4(lightViewPos, 1.f), cb_projMatrix);
                shadowMapPosH.xyz /= shadowMapPosH.w;
                float2 shadowMapUV = shadowMapPosH.xy * 0.5f + float2(1, 1) * 0.5f;
                shadowMapUV.y = 1 - shadowMapUV.y; // flip Y uv
                float pixelDepth = lightViewPos.z;
                float shadowMapDepth = linearizeDepth(tex_shadow.Sample(smp, shadowMapUV).x) + SHADOW_BIAS;
                if (pixelDepth < shadowMapDepth)
                {
                    float p_angle = acos(dot(normalize(p - light.position), light.direction));
                    float distanceFactor = saturate(length(p - light.position) / light.radius);
                    distanceFactor = 1 - sqrt(sin(distanceFactor * HalfPI)); // light falloff (attenuation)
                    float falloffFactor = 1 - pow(abs(p_angle / light.angle), light.falloffPower * 0.5f); // smooth light
                    fogSum += distanceFactor * falloffFactor;

                }
                
                //rayCurrPos += mul(float4(step, 1.f), transpose(ditherPattern));
                rayCurrPos += step;

            }
            fogSum *= width / samples;
            //fogSum /= samples;
            fogSum *= cb_fogIntensity;
            float factor = 1 - 1 / (fogSum + 1);
            //float factor = fogSum;
                
            col += light.diffuseColor * factor;
        }
    }

    return float4(col, 1.f);
}