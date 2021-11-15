struct DeferredViews
{
    float4 albedo : SV_TARGET0;
    float4 vnormal : SV_TARGET1;
    float4 specular : SV_TARGET2;
    float4 vposition : SV_TARGET3;
    //float4 refraction : SV_TARGET4;
};

struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE;
    float4 specular : SPECULAR;
};

cbuffer screenSize : register(b0)
{
    float4 cb_screenSizes;
}
cbuffer ProjectionProperties : register(b4)
{
    float cb_fieldOfView;
    float cb_aspectRatio;
    float cb_nearPlane;
    float cb_farPlane;
};
Texture2D tex_maps[2] : register(t0); // 0: summarise color, 1: small depth
Texture2D tex_crystalMap : register(t4); // crystal normal map
SamplerState smp : register(s0);
float linearizeDepth(float depth)
{
    float n = cb_nearPlane; // camera z near
    float f = cb_farPlane; // camera z far    
    return (f * n) / (f + depth * (n - f));
}

float3 normalMapping(float3 normal, float3 mappedNormal)
{
    // create change of basis matrix to transform the normal
    float3 tangent = normalize(mappedNormal - normal * dot(mappedNormal, normal));
    float3 bitangent = cross(normal, tangent);
    float3x3 tbn = float3x3(tangent, bitangent, normal);
    return mul(mappedNormal, tbn);
}

float4 main(v2p ip) : SV_TARGET
{
    //views.albedo = float4(ip.color.rgb, 1); // todo: sample from texture
    //views.vnormal = float4(ip.vNormal, 1);
    //views.specular = float4(1, 1, 1, 5.f / 256.f); //ip.specular;
    //views.vposition = ip.vPos;
    float2 uv = ip.hPos.xy / cb_screenSizes.xy;
    float3 uvBump = tex_crystalMap.Sample(smp, ip.uv * 2).xyz * 2 - 0.5;
    uvBump = normalize(uvBump) * 0.2;
    if (ip.vPos.z < linearizeDepth(tex_maps[1].Sample(smp, uv + uvBump.xy).x))
        uv += uvBump.xy;
    float o = ip.vPos.z;
    //float o = linearizeDepth(tex_maps[1].Sample(smp, uv).x);
    //return float4(o, 0, 0, 1);
    float3 color = tex_maps[0].Sample(smp, uv).xyz;
    //color = saturate(0.1 + color * 0.9);
    float lerpValue = dot(normalize(-ip.vPos.xyz), normalMapping(ip.vNormal.xyz, normalize(uvBump)));
    //float lerpValue = abs(dot(float3(0, 0, 1), ip.vNormal.xyz));
    //color = lerp(ip.color.xyz, color, lerpValue * lerpValue * lerpValue);
    color = lerp(ip.color.xyz, lerp(ip.color.xyz * color, color, 0.5), lerpValue * lerpValue * lerpValue);
    //color *= ip.color * (lerpValue*0.5+0.5);
    return float4(color, 1.f);

}