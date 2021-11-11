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

Texture2D tex_maps[1] : register(t0); // summarise color
SamplerState smp : register(s0);

float4 main(v2p ip) : SV_TARGET
{
    //views.albedo = float4(ip.color.rgb, 1); // todo: sample from texture
    //views.vnormal = float4(ip.vNormal, 1);
    //views.specular = float4(1, 1, 1, 5.f / 256.f); //ip.specular;
    //views.vposition = ip.vPos;
    float2 uv = ip.hPos.xy / cb_screenSizes.xy;
    //return float4(uv, 0, 1);
    float3 albedo = tex_maps[0].Sample(smp, uv+0.1).xyz;
    float lerpValue = abs(dot(float3(0, 0, 1), ip.vNormal));
    albedo = lerp(albedo, ip.color.xyz, 1-lerpValue*0.8);
    //albedo += ip.color.xyz * 0.1;
    return float4(albedo, 1);

}