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
    float2 uv : TEXCOORD;
    float4 normal : NORMAL;
};


DeferredViews main(v2p ip)
{
    DeferredViews views;
    views.albedo = float4(1, 0, 1, 1);  // todo: sample from texture
    views.normal = ip.normal;
    views.specular = float4(1, 1, 1, 5);
    views.wposition = ip.wPos;
    views.refraction = float4(0, 0, 0, 1);
    

    return views;
}