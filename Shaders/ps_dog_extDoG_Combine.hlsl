// ps_dog_extDoG_Combine.hlsl

Texture2D BlurSmall : register(t0); // G_sigma * I
Texture2D BlurLarge : register(t1); // G_k*sigma * I
SamplerState LinearSmp : register(s0);

cbuffer DOGParams : register(b1)
{
    float2 TexelSize;
    float  SigmaC;
    int    KernelRadiusC;

    float  SigmaE;
    float  SigmaM;
    float  SigmaA;
    float  K;
    float  Tau;      // inhibition strength τ

    float  Phi;      // XDoG soft threshold parameters (used later)
    float  Epsilon;
    int    RadiusE;
    int    RadiusM;
};

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};

float4 main(VS_OUT i) : SV_TARGET
{
    float L1 = BlurSmall.Sample(LinearSmp, i.uv).r;
    float L2 = BlurLarge.Sample(LinearSmp, i.uv).r;

    // Extended DoG response D_{σ,k,τ}
    float D = (1.0 + Tau) * L1 - Tau * L2;

    // Keep signed DoG response for LIC / later threshold
    return float4(D, D, D, 1.0);
}
