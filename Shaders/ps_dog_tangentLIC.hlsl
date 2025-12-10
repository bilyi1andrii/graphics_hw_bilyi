// ps_dog_tangentLIC.hlsl

Texture2D DoGTex : register(t0); // result from normal EDoG
Texture2D ETFTex : register(t1); // tangent field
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
    // float sigma_m = 2.0;  // along-edge sigma
    // int   radius  = 8;    // kernel radius in pixels

    // Read ETF
    float2 t = ETFTex.Sample(LinearSmp, i.uv).xy;
    float lenT = length(t);
    if (lenT < 1e-4)
    {
        t = float2(1.0, 0.0); // fallback direction
    }
    else
    {
        t /= lenT;
    }

    // convert t to per-pixel UV step
    float2 stepDir = t;
    float maxComp  = max(abs(stepDir.x), abs(stepDir.y));
    if (maxComp > 1e-5)
        stepDir /= maxComp;
    else
        stepDir = float2(0.0, 0.0);

    float2 stepUV = stepDir * TexelSize;

    float sum  = 0.0;
    float wsum = 0.0;

    for (int s = -RadiusM; s <= RadiusM; ++s)
    {
        float x = (float)s;
        float2 offsetUV = i.uv + stepUV * x;

        float v = DoGTex.Sample(LinearSmp, offsetUV).r;

        float w = gaussian(x, SigmaM);

        sum  += v * w;
        wsum += w;
    }

    float blurred = sum / max(wsum, 1e-6);

    return float4(blurred, blurred, blurred, 1.0);
}
