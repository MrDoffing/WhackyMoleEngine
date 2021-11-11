struct Input
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float3 norm : NORMAL;
};

struct g2p
{
    float4 hPos : SV_POSITION;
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

cbuffer outlineSetting : register(b2)
{
    float cb_outlineThickness;
    float3 cb_padding;
}

cbuffer ClientSize : register(b3)
{
    float4 cb_size;
};

[maxvertexcount(18)]
void main(
	triangle Input ips[3],
	inout TriangleStream<g2p> output
)
{
    float aspectRatio = cb_size.x / cb_size.y;
    
    g2p outs[3];
    for (uint i = 0; i < 3; i++)
    {
        Input ip = ips[i];
        g2p element;
        element.hPos = mul(float4(ip.pos, 1), cb_worldMatrix); // world space
        element.hPos = mul(element.hPos, cb_viewMatrix); // view space
        element.hPos = mul(element.hPos, cb_projMatrix);
        outs[i] = element;
    }
    
    float thickness = cb_outlineThickness;
    g2p linePoints[3][4];
    for (int i = 0; i < 3; i++)
    {
        g2p p1 = outs[(i + 0) % 3];
        g2p p2 = outs[(i + 1) % 3];
        g2p pEx = outs[(i + 2) % 3];
        
        float2 dir = normalize(p2.hPos.xy - p1.hPos.xy);
        float2 dir90 = float2(-dir.y, dir.x); // rotate 90 degrees
        dir90 /= float2(aspectRatio, 1); // normalize aspect ratio

        float4x4 m1 = float4x4(
            float4(1,0,0,0),
            float4(0,1,0,0),
            float4(0,0,1,0),
            float4(0,0,0,1)
        );
        m1[3][0] = dir90.x * thickness;
        m1[3][1] = dir90.y * thickness;
        
        float4x4 m2 = float4x4(
            float4(1, 0, 0, 0),
            float4(0, 1, 0, 0),
            float4(0, 0, 1, 0),
            float4(0, 0, 0, 1)
        );
        m2[3][0] = -dir90.x * thickness;
        m2[3][1] = -dir90.y * thickness;
        
        linePoints[i][0].hPos = mul(p1.hPos, m1);
        linePoints[i][1].hPos = mul(p1.hPos, m2);
        linePoints[i][2].hPos = mul(p2.hPos, m1);
        linePoints[i][3].hPos = mul(p2.hPos, m2);
    }
    
    // edges
    for (int it = 0; it < 3; it++)
    {
        output.Append(linePoints[(it + 0) % 3][0]);
        output.Append(linePoints[(it + 0) % 3][1]);
        output.Append(linePoints[(it + 0) % 3][2]);
        output.Append(linePoints[(it + 0) % 3][3]);
        output.Append(linePoints[(it + 1) % 3][1]);
        output.RestartStrip();
    }
    // fill inside
    output.Append(linePoints[0][3]);
    output.Append(linePoints[1][3]);
    output.Append(linePoints[2][3]);
}