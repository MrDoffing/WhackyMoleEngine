#include "Headers/Math.hlsli"

struct DeferredViews
{
    float4 albedo : SV_TARGET0;
    float4 vnormal : SV_TARGET1;
    float roughness : SV_TARGET2;
    float metallicness : SV_TARGET3;
    float4 emission : SV_TARGET4;
    float4 vposition : SV_TARGET5;
};
struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 emission : EMISSION;
};

float4 cb_color : register(b0);

DeferredViews main(v2p ip)
{
    DeferredViews views;
    views.albedo = float4(ip.color.rgb * cb_color.rgb, 1); // todo: sample from texture
    views.vnormal = float4(ip.vNormal, 1);
    views.roughness = ip.roughness;
    views.metallicness = ip.metallicness;
    views.emission = float4(ip.emission.rgb, 1.f);
    views.vposition = ip.vPos;
   
    float visibility = cb_color.w;
    clip(dither(ip.hPos.xy, visibility));
    clip(visibility - 0.01f); // dither isn't completely gone with 0. This ensures clipping.
    return views;
}