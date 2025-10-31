cbuffer CB_Material : register(b5)
{
    float3 emissiveColor;
    float emissiveStrength;
}

float4 main() : SV_TARGET {
    return float4(emissiveColor * emissiveStrength, 1.0);
}