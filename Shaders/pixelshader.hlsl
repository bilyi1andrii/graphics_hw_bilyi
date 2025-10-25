cbuffer lightBuffer : register(b0)
{
    float3 ambientLightColor;
    float ambientLightStrength;
}

struct PS_IN
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 inNormal : NORMAL;
};

Texture2D objTexture : TEXTURE : register(t0);
SamplerState objSamplerState : SAMPLER : register(s0);

float4 main(PS_IN input) : SV_TARGET
{
    float3 sampleColor = objTexture.Sample(objSamplerState, input.uv);
    // float3 sampleColor = input.inNormal;
    float3 ambientLight = ambientLightColor * ambientLightColor;

    float3 finalColor = sampleColor * ambientLight;
    return float4(finalColor, 1.0f);
}