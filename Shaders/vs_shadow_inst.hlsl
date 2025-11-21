cbuffer FrameCB : register(b0)
{
    float4x4 viewProj;
};

struct VS_IN
{
    float3 pos : POSITION;
    float4x4 world : INSTANCEWORLD; // per-instance
};

struct VS_OUT
{
    float4 clip : SV_POSITION;
};

VS_OUT main(VS_IN i) {
    VS_OUT o;
    float4 wpos = mul(float4(i.pos,1), i.world);
    o.clip = mul(wpos, viewProj);
    return o;
}