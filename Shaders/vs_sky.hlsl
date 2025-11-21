cbuffer CB_VS : register(b0)
{
    float4x4 viewProj;
};

struct VS_IN
{
    float3 pos : POSITION;
};

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float3 dir : TEXCOORD;
};

VS_OUT main(VS_IN input)
{
    VS_OUT o;

    o.dir = input.pos;

    float4 p = float4(input.pos, 1.0f);
    o.pos = mul(p, viewProj);

    return o;
}
