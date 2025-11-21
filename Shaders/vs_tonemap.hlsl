struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};

VS_OUT main(uint vertexID : SV_VertexID)
{
    VS_OUT o;

    // Full-screen triangle in clip space
    float2 positions[3] = {
        float2(-1.0f, -1.0f), // bottom-left
        float2(-1.0f,  3.0f), // top-left beyond
        float2( 3.0f, -1.0f)  // bottom-right beyond
    };

    float2 uvs[3] = {
        float2(0.0f, 1.0f),
        float2(0.0f, -1.0f),
        float2(2.0f, 1.0f)
    };

    o.pos = float4(positions[vertexID], 0.0f, 1.0f);
    o.uv  = uvs[vertexID];
    return o;
}
