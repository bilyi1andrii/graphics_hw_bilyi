// ps_dog_finalXDoG.hlsl

Texture2D InputTex : register(t0); // tonemapped or base color
Texture2D EdgeTex : register(t1); // DoG/LIC scalar in .r
SamplerState LinearSmp : register(s0);

cbuffer DOGParams : register(b1)
{
    float2 TexelSize;
    float SigmaC;
    int KernelRadiusC;

    float SigmaE;
    float SigmaM;
    float SigmaA;
    float K;
    float Tau;

    float Phi;
    float Epsilon;
    int RadiusE;
    int RadiusM;
};

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
};

float xdog(float D, float phi, float epsilon)
{
    // XDoG mapping: (1 + tanh(phi * (D - epsilon))) / 2 → [0, 1]
    return 0.5 * (1.0 + tanh(phi * (D - epsilon)));
}

float4 main(VS_OUT i) : SV_TARGET
{
    float D = EdgeTex.Sample(LinearSmp, i.uv).r;

    // Sometimes edges are negative; often we want to invert sign here.
    // Try both D and -D to see which one gives nice dark edges.
    float edgeMask = xdog(-D, Phi, Epsilon); // NOTE: -D here

    // We want dark lines → invert mask
    float lines = 1.0 - edgeMask;

    // clamp and output grayscale
    lines = saturate(lines);
    return float4(lines.xxx, 1.0);
}
