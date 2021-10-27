struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ClientSize : register(b0)
{
    float4 cb_size;
};
cbuffer CameraProperties : register(b1)
{
    float4 cb_cam_position;
    float4 cb_cam_forward;
    float4 cb_cam_up;
    float4 cb_cam_right;
}

struct DirectionalLight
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
    DirectionalLight cb_light;
}

cbuffer SSAOKernels : register(b3)
{
    float3 kernels[16];
}

Texture2D tex_maps[5] : register(t0);
Texture2D tex_cookie : register(t10);
SamplerState smp;

#define HalfPI 1.570796327f

float3 lighting(DirectionalLight light, float3 wpos, float3 albedo, float3 normal, float4 specularReflectionAndIntensity, float3 toCam)
{
    float3 toLight = light.position - wpos;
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

float4 main(v2p ip) : SV_TARGET
{
    float2 uv = ip.hPos.xy / cb_size.xy;
    
	// deferred maps
    float3 albedo = tex_maps[0].Sample(smp, uv).xyz;
    float3 normal = tex_maps[1].Sample(smp, uv).xyz;
    float4 specular = tex_maps[2].Sample(smp, uv);
    float3 wpos = tex_maps[3].Sample(smp, uv).xyz;
    //float refraction = tex_maps[4].Sample(smp, uv).x; // not used currently
    
    float3 toCam = normalize(cb_cam_position.xyz - wpos.xyz);

    float3 toLight = cb_light.position - wpos;
    float distanceToLight = length(toLight);
    toLight /= distanceToLight;
    float angle = acos(dot(-toLight, cb_light.direction));
    if (distanceToLight < cb_light.radius && angle < cb_light.angle) // skip light calculation if outside bounding sphere or if angle is greater than threshold
    {
        float cookieFactor = 1.f;
        if (cb_light.useTexture)
        {
            float3 viewPos = mul(float4(wpos, 1), cb_light.viewMat).xyz; // view position
            float2 cookieUV = viewPos.xy / viewPos.z; // normalize view position (depth = 1)
            cookieUV /= tan(cb_light.angle); // map [-radius, radius] -> [-1, 1]
            cookieUV = cookieUV * 0.5f + 0.5f; // map [-1, 1] -> [0, 1]
            cookieFactor = tex_cookie.Sample(smp, cookieUV).x;
        }
                
        float falloffFactor = 1 - pow(abs(angle / cb_light.angle), cb_light.falloffPower); // smooth light
        float3 col = lighting(cb_light, wpos, albedo, normal, specular, toCam) * falloffFactor * cookieFactor;
        return float4(col, 1);
    }
    return float4(0, 0, 0, 1);
}