struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};

#define SPOTLIGHTBATCH_COUNT 32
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
    int cb_lightCount;
    float3 cb_padding;
    Spotlight cb_lights[SPOTLIGHTBATCH_COUNT];
}

cbuffer SSAOKernels : register(b3)
{
    float3 kernels[16];
}

Texture2D tex_maps[5] : register(t0);
Texture2D tex_cookie : register(t10);
SamplerState smp : register(s0);

#define HalfPI 1.570796327f

float3 lighting(Spotlight light, float3 pos, float3 albedo, float3 normal, float4 specularReflectionAndIntensity, float3 toCam)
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

float planeIntersection(float3 rayPos, float3 rayDir, float3 planePos, float3 planeDir)
{
    float nl = dot(planeDir, rayDir);
    if (nl == 0)
        return 0;
    float t = dot(planePos - rayPos, planeDir) / nl;
    return t;
}

bool coneIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, out float2 t)
{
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
        return true; // hit
    }
    return false; // miss
}

bool spotlightIntersection(float3 rayPos, float3 rayDir, float3 conePos, float3 coneDir, float coneAngle, float coneRadius, out float2 t)
{
    t = float2(0, 0);
    float2 coneT;
    if (coneIntersection(rayPos, rayDir, conePos, coneDir, coneAngle, coneT))
    {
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
                return false; // both points behind
            return true;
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
                return false; // both points behind
            return true;
        }
    }
    return false;
}

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 vnormal = tex_maps[1].Sample(smp, uv).xyz;
    float4 specular = tex_maps[2].Sample(smp, uv);
    float4 emission = tex_maps[3].Sample(smp, uv);
    float3 vpos = tex_maps[4].Sample(smp, uv).xyz;
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently

    float3 toCam = normalize(-vpos.xyz);

    float3 col = float3(0, 0, 0);
    for (int i = 0; i < cb_lightCount; i++)
    {
        Spotlight light = cb_lights[i];
        float3 toLight = light.position - vpos;
        float distanceToLight = length(toLight);
        toLight /= distanceToLight;
        float angle = acos(dot(-toLight, light.direction));
        if (distanceToLight < light.radius && angle < light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
        {
            float3 lightViewPos = mul(float4(vpos, 1), light.viewMat).xyz; // view position
            float2 cookieUV = lightViewPos.xy / lightViewPos.z; // normalize view position (depth = 1)
            cookieUV /= tan(light.angle); // map [-radius, radius] -> [-1, 1]
            cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
            float cookieFactor = tex_cookie.Sample(smp, cookieUV).x;
                
            float falloffFactor = 1 - pow(abs(angle / light.angle), light.falloffPower); // smooth light
            col += lighting(light, vpos, albedo, vnormal, specular, toCam) * falloffFactor * cookieFactor;
        }
        
        float2 t;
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
                int samples = 9;
                float fogSum = 0;
                for (int j = 0; j < samples; j++)
                {
                    float f = (float) j / (samples - 1);
                    float3 p = lerp(pBegin, pEnd, f);
                    float p_angle = acos(dot(normalize(p - light.position), light.direction));
                    float distanceFactor = saturate(length(p-light.position) / light.radius);
                    distanceFactor = 1 - sqrt(sin(distanceFactor * HalfPI)); // light falloff (attenuation)
                    float falloffFactor = 1 - pow(abs(p_angle / light.angle), light.falloffPower); // smooth light
                    fogSum += distanceFactor * falloffFactor;
                }
                fogSum /= samples; // average sample count
                fogSum *= width;
                fogSum *= 0.5f;
                float factor = 1 - 1 / (fogSum + 1);
                
                col += light.diffuseColor * factor;
            }
        }
    }

    return float4(col, 1);
}