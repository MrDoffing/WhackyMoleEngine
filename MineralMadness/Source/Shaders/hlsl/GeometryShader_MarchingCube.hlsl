#include "Headers/Terrain.hlsli"
struct v2g
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float3 vNormal : NORMAL;
    float3 color : COLOR0;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 wPos : WORLD_POSITION;
    float3 wNormal : WORLD_NORMAL;
    float drawMoss : DRAWMOSS;
    float voxelComponents[NR_VOXEL_COMPONENTS] : VOXELCOMPONENT; // size = nr voxel component
    //float3 hNormal : SCREEN_NORMAL;
};


struct g2p
{
    float4 hPos : SV_Position;
    float4 vPos : VIEW_POSITION;
    float3 vNormal : NORMAL;
    float3 color : COLOR0;
    float roughness : ROUGHNESS;
    float metallicness : METALLICNESS;
    float4 wPos : WORLD_POSITION;
    float3 wNormal : WORLD_NORMAL;
    float drawMoss : DRAWMOSS;
    float voxelComponents[NR_VOXEL_COMPONENTS] : VOXELCOMPONENT; // size = nr voxel component
    float layer : LAYER;
    //float3 hNormal : SCREEN_NORMAL;
    

};
g2p makeVertex(v2g other)
{
    g2p vertex;
    vertex.hPos = other.hPos;
    vertex.vPos = other.vPos;
    vertex.vNormal = other.vNormal;
    vertex.color = other.color;
    vertex.roughness = other.roughness;
    vertex.metallicness = other.metallicness;
    vertex.wPos = other.wPos;
    vertex.wNormal = other.wNormal;
    vertex.drawMoss = other.drawMoss;

    for (int i = 0; i < NR_VOXEL_COMPONENTS; i++)
    {
        vertex.voxelComponents[i] = other.voxelComponents[i];
    }
    return vertex;
}

cbuffer camBuffer : register(b1)
{
    CameraMatrices cb_camMatrices;
};

cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
}

[maxvertexcount(3 * MAX_LAYERS)]
void main(
	triangle v2g input[3] : SV_POSITION,
	inout TriangleStream<g2p> output
)
{
    if (cb_global.test.w != 0)
    {    
        uint nrLayers = clamp((uint) cb_global.test.x, 1, MAX_LAYERS);
        // reverse order to render top layer first, small optimization
        for (uint iLayer = nrLayers - 1; iLayer > 0; iLayer--)
        {
            for (uint iTri = 0; iTri < 3; iTri++)
            {
                g2p vertex = makeVertex(input[iTri]);
                float layerDistance = 0.05f / nrLayers;
                layerDistance *= cb_global.test.y;
                
                //layerDistance += abs(sin(cb_global.time * 6)) * 0.01; // partey
                vertex.wPos += float4(vertex.wNormal * layerDistance * iLayer, 0.f);
                vertex.vPos = mul(vertex.wPos, cb_camMatrices.viewMatrix);
                
                vertex.hPos = mul(vertex.vPos, cb_camMatrices.projMatrix); // homogenous space

                vertex.layer = iLayer;

                output.Append(vertex);

            }
            output.RestartStrip();
        }
    }
    
    // throughput the normal terrain
    for (uint i = 0; i < 3; i++)
    {
        g2p vertex = makeVertex(input[i]);
        vertex.layer = 0;
        output.Append(vertex);
    }
}