// ps_dog_blurTensorX.hlsl

Texture2D InputTensor : register(t0); // E,F,G stored in rgb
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

float gaussian(float x, float sigma)
{
    float s2 = sigma * sigma;
    return exp(-x*x / (2.0 * s2));
}

float4 main(VS_OUT i) : SV_TARGET
{
    float3 sum = 0.0;
    float  wsum = 0.0;

    // blur in X
    for (int s = -KernelRadiusC; s <= KernelRadiusC; ++s)
    {
        float dist = (float)s;
        float2 offset = float2(dist * TexelSize.x, 0.0);
        float  w = gaussian(dist, SigmaC);

        float3 val = InputTensor.Sample(LinearSmp, i.uv + offset).rgb;

        sum  += val * w;
        wsum += w;
    }

    float3 blurred = sum / max(wsum, 1e-6);

    return float4(blurred, 1.0);
}
