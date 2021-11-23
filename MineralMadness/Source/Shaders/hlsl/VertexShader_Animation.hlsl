struct input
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

#define MAX_BONE_COUNT 4
struct BoneData
{
    int boneIndex[MAX_BONE_COUNT] : BONEINDEX; //The bone ids of the bones affecting the vertex.
    float boneWeights[MAX_BONE_COUNT] : BONEWEIGHT; //The weights for the X bones 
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

cbuffer matrixBuffer : register(b0)
{
    float4x4 cb_worldMatrix;
    float4x4 cb_worldInvTransMatrix;
};

cbuffer camBuffer : register(b1)
{
    float4x4 cb_viewMatrix;
    float4x4 cb_projMatrix;
    float4x4 cb_viewProjMatrix;
};
#define MAX_BONE_MATRICES 64
cbuffer BoneMatricesBuffer : register(b2)
{
    float4x4 boneMatrices[MAX_BONE_MATRICES];
};

v2p main(input ip, materialColor mc, BoneData bd)
{
    v2p output;
    float4 finalPos = float4(0.f, 0.f, 0.f, 0.f);
    float3 finalNormal = float3(0.f, 0.f, 0.f);
    for (int i = 0; i < MAX_BONE_COUNT; i++)
    {
         if(bd.boneIndex[i] != -1)
         { 
            float4 localPos = mul(float4(ip.pos, 1.0f), boneMatrices[bd.boneIndex[i]]);
            finalPos += (localPos * bd.boneWeights[i]);
            float3 localNormal = mul(ip.norm, boneMatrices[bd.boneIndex[i]]);
            finalNormal += localNormal * bd.boneWeights[i];
         }
      
    }
    if (finalPos.x == 0.f && finalPos.y == 0.f && finalPos.z == 0.f && finalPos.w == 0.f)
    {
        finalPos = float4(ip.pos, 1.0f);
    }
    
    output.vPos = mul(finalPos, cb_worldMatrix); // world space
    output.vPos = mul(output.vPos, cb_viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_projMatrix);
    output.uv = ip.uv;
    output.vNormal = mul(float4(finalNormal, 0), cb_worldInvTransMatrix).xyz; // world space
    output.vNormal = mul(float4(output.vNormal, 0), cb_viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal.xyz);
    output.color = mc.color;
    output.specular = mc.specular;

    return output;
}