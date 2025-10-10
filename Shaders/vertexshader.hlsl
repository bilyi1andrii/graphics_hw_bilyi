cbuffer mycBuffer : register(b0)
{
    float4x4 mat;
};

struct VS_IN
{
    float3 pos : POSITION;
    float2 uv : TEXCOORD;
    float4x4 world : INSTANCEWORLD; // per-instance

};

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
};

VS_OUT main(VS_IN i) {
    VS_OUT o;
    float4 wpos = mul(float4(i.pos,1), i.world);
    o.pos = mul(wpos, mat);
    o.uv  = i.uv;
    return o;
}