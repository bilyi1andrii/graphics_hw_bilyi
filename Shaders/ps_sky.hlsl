TextureCube skyTex : register(t0);
SamplerState skySmp : register(s0);

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float3 dir : TEXCOORD;
};

float4 main(VS_OUT input) : SV_Target
{
    float3 dir = normalize(input.dir);
    return skyTex.Sample(skySmp, dir);
}
