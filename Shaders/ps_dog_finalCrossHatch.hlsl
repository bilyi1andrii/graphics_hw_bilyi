// ps_dog_finalCrossHatch.hlsl

Texture2D InputTex : register(t0);  // optional, unused here
Texture2D EdgeTex  : register(t1);  // DoG/LIC scalar
Texture2D HatchTex : register(t2);  // cross-hatch pattern (tileable)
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
    float  Phi;       // contrast
    float  Epsilon;   // offset
    int    RadiusE;

    int    RadiusM;
    float  PaletteLevels;   // e.g. 4, 8, 16
    float  DitherStrength;  // 0..1
    float  HatchThreshold0;   // e.g. 0.2

    float  HatchThreshold1;   // e.g. 0.4
    float  HatchThreshold2;   // e.g. 0.6
    float  HatchScale0;       // pattern frequency for layer 0
    float  HatchScale1;       // layer 1

    float  HatchScale2;       // layer 2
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
    // -------------------------------------------------
    // 1) Read DoG/LIC response and map to "darkness"
    // -------------------------------------------------
    float D = EdgeTex.Sample(LinearSmp, i.uv).r;

    // Map D -> base grayscale v in [0,1]
    float v = 0.5 - (D - Epsilon) * Phi;
    v = saturate(v);

    // We want d = darkness (0 = white, 1 = black)
    float d = v;    // darker regions → higher d

    // -------------------------------------------------
    // 2) Start with white paper
    // -------------------------------------------------
    float3 col = float3(1.0, 1.0, 1.0);

    // -------------------------------------------------
    // 3) Add hatch layers depending on darkness
    //
    //    Assumption: HatchTex is white background with
    //    black lines (values near 0 where lines are).
    //
    //    We multiply col by hatch value:
    //    - if hatch ~1 → unchanged (white)
    //    - if hatch ~0 → becomes black strokes
    // -------------------------------------------------

    // Layer 0: lightest hatch (applied first)
    if (d > HatchThreshold0)
    {
        float2 uv0 = i.uv * HatchScale0;
        float h0 = HatchTex.Sample(LinearSmp, uv0).r;
        col *= h0;               // darken where lines are
    }

    // Layer 1: rotated 45°, denser
    if (d > HatchThreshold1)
    {
        float2 uv1 = rotate2D(i.uv * HatchScale1, 0.785398f); // ~45°
        float h1 = HatchTex.Sample(LinearSmp, uv1).r;
        col *= h1;
    }

    // Layer 2: rotated -45°, even denser
    if (d > HatchThreshold2)
    {
        float2 uv2 = rotate2D(i.uv * HatchScale2, -0.785398f); // ~-45°
        float h2 = HatchTex.Sample(LinearSmp, uv2).r;
        col *= h2;
    }

    return float4(col, 1.0);
}
