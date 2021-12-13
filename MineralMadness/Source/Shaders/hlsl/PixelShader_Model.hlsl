struct DeferredViews
{
    float4 albedo : SV_TARGET0;
    float4 vnormal : SV_TARGET1;
    float4 specular : SV_TARGET2;
    float4 emission : SV_TARGET3;
    float4 vposition : SV_TARGET4;
};
struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float2 uv : TEXCOORD;
    float3 vNormal : NORMAL;
    float4 color : DIFFUSE;
    float4 specular : SPECULAR;
    float4 emission : EMISSION;
};

float4 cb_color : register(b0);

DeferredViews main(v2p ip)
{
    DeferredViews views;
    views.albedo = float4(ip.color.rgb * cb_color.rgb, 1); // todo: sample from texture
    views.vnormal = float4(ip.vNormal, 1);
    views.specular = float4(1, 1, 1, 5.f / 256.f); //ip.specular;
    views.emission = float4(ip.emission.rgb, 1.f);
    views.vposition = ip.vPos;

    return views;
}