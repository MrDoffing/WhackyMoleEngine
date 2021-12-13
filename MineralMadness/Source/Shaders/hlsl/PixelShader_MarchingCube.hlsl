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
    float3 vNormal : NORMAL;
    float3 color : COLOR0;
};


DeferredViews main(v2p ip)
{
    DeferredViews views;
    views.albedo = float4(ip.color, 1);
    views.vnormal = float4(ip.vNormal, 1);
    views.specular = float4(1, 1, 1, 5.f / 256.f);
    views.emission = float4(0, 0, 0, 1.f);
    views.vposition = ip.vPos;

    return views;
}