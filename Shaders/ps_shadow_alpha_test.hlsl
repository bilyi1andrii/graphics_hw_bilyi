// Depth-only shadow pass for cut-out materials: drops the texels below the alpha cutoff.
cbuffer CB_PBRMaterial : register(b1)
{
    float3 albedoInput;
    float metallicInput;

    float3 emissiveColor;
    float emissiveStrength;

    float aoInput;
    float roughnessInput;
    float opacity;
    uint packedMetallicRoughness;

    float alphaCutoff;
}

Texture2D AlbedoMap : register(t0);
SamplerState objSamplerState : register(s0);

struct PS_IN
{
    float4 clip : SV_POSITION;
    float2 uv : TEXCOORD;
};

void main(PS_IN input)
{
    clip(AlbedoMap.Sample(objSamplerState, input.uv).a - alphaCutoff);
}
