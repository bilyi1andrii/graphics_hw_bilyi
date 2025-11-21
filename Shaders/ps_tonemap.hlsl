Texture2D HDRTexture : register(t0);
SamplerState LinearSampler : register(s0);

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};

float3 ToneMapReinhard(float3 x)
{
    // simple Reinhard
    return x / (1.0f + x);
}

float4 main(VS_OUT input) : SV_TARGET
{
    // sample HDR color (linear space)
    float3 hdrColor = HDRTexture.Sample(LinearSampler, input.uv).rgb;

    // tone mapping
    float3 mapped = ToneMapReinhard(hdrColor);

    // gamma encode (linear -> sRGB)
    mapped = pow(mapped, 1.0f / 2.2f);

    return float4(mapped, 1.0f);
}
