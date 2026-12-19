cbuffer LightFrameCB : register(b0) { float4x4 viewProj; };
cbuffer ObjectCB : register(b1) { float4x4 world; };

struct VS_IN {
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
};

struct VS_OUT {
    float4 clip : SV_POSITION;
    float2 uv : TEXCOORD;
};

VS_OUT main(VS_IN i) {
    VS_OUT o;
    float4 wpos = mul(float4(i.pos, 1), world);
    o.clip = mul(wpos, viewProj);
    o.uv = i.uv;
    return o;
}
