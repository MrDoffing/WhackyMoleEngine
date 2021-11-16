struct Input
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct materialColor
{
    float4 color : DIFFUSE;
    float4 specular : SPECULAR;
};

Input main(Input ip, materialColor mc)
{
    return ip;
}