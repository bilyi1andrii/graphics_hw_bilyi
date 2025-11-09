cbuffer FrameCB : register(b0) { float4x4 viewProj; };

struct VS_IN {
    float3 pos : POSITION;
};

struct VS_OUT {
    float4 clip : SV_POSITION;
};

VS_OUT main(VS_IN i) {
    VS_OUT o;
    o.clip = mul(float4(i.pos,1), viewProj);
    return o;
}
