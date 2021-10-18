struct DeferredViews
{
    float4 albedo : SV_TARGET0;
    float4 normal : SV_TARGET1;
    float4 specular : SV_TARGET2;
    float4 wposition : SV_TARGET3;
    float4 refraction : SV_TARGET4;
};
struct v2p
{
    float4 hPos : SV_Position;
    float4 wPos : VIEW_POSITION;
    float3 normal : NORMAL;
};


DeferredViews main(v2p ip)
{
    DeferredViews views;
    views.albedo = float4(98 / 255.f, 105 / 255.f, 81 / 255.f, 1);
    views.normal = float4(ip.normal, 1);
    views.specular = float4(1, 1, 1, 5);
    views.wposition = ip.wPos;
    views.refraction = float4(0, 0, 0, 1);
    

    return views;
}