cbuffer FrameCB : register(b0) { float4x4 viewProj; };
struct VS_IN {
    float3 pos : POSITION;
    float2 uv  : TEXCOORD;      // ignored here
    float4x4 world : INSTANCEWORLD;
};
struct VS_OUT {
    float4 clip : SV_POSITION;
    float2 uv   : TEXCOORD;
};
cbuffer GroundCB : register(b1) { float2 uvScale; float2 _pad; };

VS_OUT main(VS_IN i) {
    VS_OUT o;
    float4 wpos = mul(float4(i.pos,1), i.world);
    o.clip = mul(wpos, viewProj);
    // World-position-based UVs
    o.uv = wpos.xz * uvScale;   // e.g., uvScale = (0.2, 0.2) for more tiling
    return o;
}
