struct DeferredViews
{
    float4 albedo : SV_TARGET0;
    float4 normal : SV_TARGET1;
    float4 specular : SV_TARGET2;
    float4 vposition : SV_TARGET3;
    float4 refraction : SV_TARGET4;
};
struct v2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float4 normal : NORMAL;
};


DeferredViews main(v2p ip)
{
    DeferredViews views;
    views.albedo = float4(1, 0, 0, 1);
    views.normal = ip.normal;
    views.specular = float4(0.5f, 0.5f, 0.5f, 1);
    views.vposition = ip.vPos;
    views.refraction = float4(1, 1, 1, 1);
    

    return views;
}