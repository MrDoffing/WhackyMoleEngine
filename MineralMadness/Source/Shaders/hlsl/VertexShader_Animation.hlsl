#include "Headers/Common.hlsli"

struct input
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct materialColor
{
    float4 color : DIFFUSE;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 emission : EMISSION;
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
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 emission : EMISSION;
};

cbuffer matrixBuffer : register(b0)
{
    ObjectMatrices cb_objMatrices;
};

cbuffer camBuffer : register(b1)
{
    CameraMatrices cb_camMatrices;
};
#define MAX_BONE_MATRICES 99 // Number of bones our current mole has, funilly enough I changed it to 20 and it still animated the same??
cbuffer BoneMatricesBuffer : register(b2)
{
    float4x4 boneMatrices[MAX_BONE_MATRICES];
};

v2p main(input ip, materialColor mc, BoneData bd)
{
    v2p output;
    float4 finalPos = float4(0.f, 0.f, 0.f, 0.f);
    float4 finalNormal = float4(0.f, 0.f, 0.f, 0.f);

    // Linear blend skinning: sum(weight * (boneMatrix * vertex))
    float weightSum = 0.0f;
    [unroll]
    for (int i = 0; i < MAX_BONE_COUNT; i++)
    {
        const int idx = bd.boneIndex[i];
        const float w = bd.boneWeights[i];
        if (idx >= 0 && idx < MAX_BONE_MATRICES && w > 0.0f)
        {
            finalPos += mul(float4(ip.pos, 1.0f), boneMatrices[idx]) * w;
            finalNormal += mul(float4(ip.norm, 0.0f), boneMatrices[idx]) * w;
            weightSum += w;
        }
    }

    if (weightSum > 0.0f)
    {
        finalPos /= weightSum;
        finalNormal /= weightSum;
    }
    else
    {
        // Fallback if vertex has no skinning weights
        finalPos = float4(ip.pos, 1.0f);
        finalNormal = float4(ip.norm, 0.0f);
    }

    output.vPos = mul(finalPos, cb_objMatrices.worldMatrix); // world space
    output.vPos = mul(output.vPos, cb_camMatrices.viewMatrix); // view space
    output.hPos = mul(output.vPos, cb_camMatrices.projMatrix);
    output.uv = ip.uv;
    output.vNormal = mul(finalNormal, cb_objMatrices.worldInvTransMatrix).xyz; // world space
    output.vNormal = mul(float4(output.vNormal, 0), cb_camMatrices.viewMatrix).xyz; // view space
    output.vNormal = normalize(output.vNormal.xyz);
    output.color = mc.color;
    output.roughness = mc.roughness;
    output.metallicness = mc.metallicness;
    output.emission = mc.emission;

    return output;
}