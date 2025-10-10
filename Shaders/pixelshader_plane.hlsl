// PS inputs must match what VS writes
struct PS_IN {
    float4 clip : SV_POSITION;
    float2 uv   : TEXCOORD;
};

// Texture + sampler
Texture2D albedoTex : register(t0);
SamplerState samp   : register(s0);

float4 main(PS_IN i) : SV_TARGET
{
    return albedoTex.Sample(samp, i.uv);
}
