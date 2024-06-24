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
    float displacement : DISPLACEMENT;
    int layer : LAYER;
    int nrLayers : NR_LAYERS;
};
// remember to add to teh default triangle att the bottom, or else it will not compile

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

cbuffer terrainBuffer : register(b2)
{
    TerrainInfo cb_terrain;
}

cbuffer globalBuffer : register(b13)
{
    GlobalBuffer cb_global;
}

float getNrLayers(float distance, float layerSettings)
{
    // Define the thresholds and corresponding layer values
    float layers1 = min(layerSettings, 10.f);
    float layers2 = min(layerSettings, 5.f);
    float layers3 = min(layerSettings, 3.f);
    float layers4 = 1.0f;
    
    // Use smoothstep to create transitions. Change for for distance adjustments
    float t1 = smoothstep(0.0f, 1.0f, distance);
    float t2 = smoothstep(1.0f, 3.0f, distance);
    float t3 = smoothstep(3.0f, 5.0f, distance);

    // Interpolate between the layers based on distance
    float nrLayers = layers1 * (1.0f - t1) + layers2 * t1 * (1.0f - t2) + layers3 * t2 * (1.0f - t3) + layers4 * t3;

    return nrLayers;
}

[maxvertexcount(3 * MAX_LAYERS)]
void main(
	triangle v2g input[3] : SV_POSITION,
	inout TriangleStream<g2p> output
)
{
    if (cb_terrain.detailSetting == 1)
    {
        uint nrLayers = clamp((uint) cb_terrain.maxLayers, 1, MAX_LAYERS);
        // LoD
        if (nrLayers > 1.f)
        {
            const float distance = input[0].vPos.z;
            nrLayers = round(getNrLayers(distance, nrLayers));
            nrLayers = clamp(nrLayers, 1, MAX_LAYERS);
        }
        
        float4 averagePos = (input[0].wPos + input[0].wPos + input[0].wPos) / 3.f;
        float3 displacement = float3(1, 0, 0);
        for (int i = 0; i < 20; i++)
        {
            const float4 sphere = cb_terrain.displaceSpheres[i];
            float dist = pointInSphere(averagePos.xyz, sphere.xyz, sphere.w * 1.);
            dist = pow(dist, 0.5); // TBD
            displacement.x = min(displacement.x, dist);
        }
        
        // reverse order to render top layer first, small optimization
        for (uint iLayer = nrLayers - 1; iLayer > 0; iLayer--)
        {
            for (uint iTri = 0; iTri < 3; iTri++)
            {
                g2p vertex = makeVertex(input[iTri]);
                float layerDistance = 0.07f / (float) nrLayers;
                layerDistance *= displacement.x;
                //layerDistance *= cb_global.test.y;
                
                //layerDistance += abs(sin(cb_global.time * 6)) * 0.01; // partey
                vertex.wPos += float4(vertex.wNormal * layerDistance * iLayer, 0.f);
                vertex.vPos = mul(vertex.wPos, cb_camMatrices.viewMatrix);
                vertex.hPos = mul(vertex.vPos, cb_camMatrices.projMatrix); // homogenous space

                vertex.layer = iLayer;
                vertex.nrLayers = nrLayers;
                vertex.displacement = displacement.x;
                output.Append(vertex);

            }
            output.RestartStrip();
        }
    }
    
    // throughput the normal terrain. Set afterwards since usually under layers
    for (uint i = 0; i < 3; i++)
    {
        g2p vertex = makeVertex(input[i]);
        vertex.layer = 0;
        vertex.nrLayers = 0;
        vertex.displacement = 1;

        output.Append(vertex);
    }
}