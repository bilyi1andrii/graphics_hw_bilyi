Texture2D InputTex : register(t0);
Texture2D EdgeTex  : register(t1);
Texture2D HatchTex : register(t2);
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
    float  PaletteLevels;
    float  DitherStrength;
    float  HatchThreshold0;

    float  HatchThreshold1;
    float  HatchThreshold2;
    float  HatchScale0;
    float  HatchScale1;

    float  HatchScale2;
};

// 2x2 rotation helper
float2 rotate2D(float2 p, float angle)
{
    float s = sin(angle);
    float c = cos(angle);
    float2x2 R = float2x2(c, -s,
                          s,  c);
    return mul(p, R);
}

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};

float4 main(VS_OUT i) : SV_TARGET
{
    float D = EdgeTex.Sample(LinearSmp, i.uv).r;


    float v = 0.5 - (D - Epsilon) * Phi;
    v = saturate(v);

    float d = v;


    float3 col = float3(1.0, 1.0, 1.0);

    if (d > HatchThreshold0)
    {
        float2 uv0 = i.uv * HatchScale0;
        float h0 = HatchTex.Sample(LinearSmp, uv0).r;
        col *= h0;
    }

    if (d > HatchThreshold1)
    {
        float2 uv1 = rotate2D(i.uv * HatchScale1, 0.785398f);
        float h1 = HatchTex.Sample(LinearSmp, uv1).r;
        col *= h1;
    }

    if (d > HatchThreshold2)
    {
        float2 uv2 = rotate2D(i.uv * HatchScale2, -0.785398f);
        float h2 = HatchTex.Sample(LinearSmp, uv2).r;
        col *= h2;
    }

    return float4(col, 1.0);
}
