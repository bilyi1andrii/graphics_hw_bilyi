struct PS_IN
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
};

Texture2D objTexture : TEXTURE : register(t0);
SamplerState objSamplerState : SAMPLER : register(s0);

float4 main(PS_IN input) : SV_TARGET
{
    float3 pixelColor = objTexture.Sample(objSamplerState, input.uv);
    return float4(pixelColor, 1.0f);
}