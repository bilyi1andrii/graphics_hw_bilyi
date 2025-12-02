cbuffer FrameCB : register(b0) { float4x4 viewProj; };
cbuffer ObjectCB : register(b1) { float4x4 world; };

struct VS_IN {
    float3 pos : POSITION;
    float2 uv  : TEXCOORD;
    float3 inNormal: NORMAL;
    float3 inTangent: TANGENT;
};

struct VS_OUT {
    float4 clip : SV_POSITION;
    float2 uv   : TEXCOORD;
    float3 outNormal : NORMAL;
    float3 outTangent : TANGENT;
    float3 outWorldPos : WORLD_POSITION;
};

VS_OUT main(VS_IN i) {
    VS_OUT o;
    float4 wpos = mul(float4(i.pos,1), world);
    o.clip = mul(wpos, viewProj);
    o.uv = i.uv;
    o.outNormal = normalize(mul(float4(i.inNormal, 0.0f), world));
    o.outTangent = normalize(mul(float4(i.inTangent, 0.0f), world).xyz);
    o.outWorldPos = wpos;
    return o;
}
