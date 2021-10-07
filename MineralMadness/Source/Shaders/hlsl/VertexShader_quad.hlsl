struct Input
{
    float2 pos : POSITION;
    float2 uv : TEXCOORD;
};
struct v2p
{
    float4 hPos : SV_POSITION;
    float2 uv : TEXCOORD;
};

cbuffer ScreenCoord : register(b0)
{
    float2 cb_coord_topLeft;
    float2 cb_coord_bottomRight;
}

v2p main(Input ip)
{
    v2p output;
    
    // flip y coord of rect
    float h = cb_coord_bottomRight.y - cb_coord_topLeft.y;
    float2 rect_tl = cb_coord_topLeft;
    rect_tl.y += h - 1;
    float2 rect_br = cb_coord_bottomRight;
    rect_br.y += h - 1;
    
    // calc vertex position
    float2 screenUV = ip.pos.xy * 0.5f + 0.5f; // to uv coords [0,1]
    screenUV = rect_tl + screenUV * (rect_br - rect_tl); // map to rect
    screenUV = screenUV * 2 - 1; // to screen coord [-1,1]
    
    // set vertex
    output.hPos = float4(screenUV, 0, 1);
    output.uv = ip.uv;
    return output;
}