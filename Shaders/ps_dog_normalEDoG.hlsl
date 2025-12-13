Texture2D SrcTex  : register(t0);
Texture2D ETFTex  : register(t1);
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

float luminance(float3 c)
{
    return dot(c, float3(0.299, 0.587, 0.114));
}

float gaussian(float x, float sigma)
{
    float s2 = sigma * sigma;
    return exp(-x*x / (2.0 * s2));
}

float4 main(VS_OUT i) : SV_TARGET
{

    float2 t = ETFTex.Sample(LinearSmp, i.uv).xy;
    float lenT = length(t);
    if (lenT < 1e-4)
    {
        t = float2(0.0, 1.0);
    }
    else
    {
        t /= lenT;
    }

    float2 n = float2(-t.y, t.x);

    float2 stepDir = n;
    float maxComp = max(abs(stepDir.x), abs(stepDir.y));
    if (maxComp > 1e-5)
        stepDir /= maxComp;
    else
        stepDir = float2(0.0, 0.0);

    float2 stepUV = stepDir * TexelSize;

    float sum = 0.0;
    float wsum = 0.0;

    for (int s = -RadiusE; s <= RadiusE; ++s)
    {
        float x = (float)s;

        float2 offsetUV = i.uv + stepUV * x;

        float3 col = SrcTex.Sample(LinearSmp, offsetUV).rgb;
        float  L   = luminance(col);

        float w1 = gaussian(x, SigmaE);
        float w2 = gaussian(x, SigmaE * K);

        float w = (1.0 + Tau) * w1 - Tau * w2;

        sum  += L * w;
        wsum += w;
    }

    float response = sum / max(abs(wsum), 1e-6);

    float scale = 2.0;
    float v = 0.5 + 0.5 * response * scale;
    v = saturate(v);

    return float4(v, v, v, 1.0);
}
