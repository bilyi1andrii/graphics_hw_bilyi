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
    float  Tau;

    float  Phi;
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

    float D = (1.0 + Tau) * L1 - Tau * L2;

    return float4(D, D, D, 1.0);
}
