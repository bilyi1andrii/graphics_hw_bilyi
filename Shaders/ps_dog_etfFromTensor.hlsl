// ps_dog_etfFromTensor.hlsl

Texture2D TensorTex : register(t0);
SamplerState LinearSmp : register(s0);

// Reuse same DOGParams cbuffer as other DOG passes
// (slot & layout must match your C++ dogCB binding)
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
    float4 t = TensorTex.Sample(LinearSmp, i.uv);
    float E = t.x;
    float F = t.y;
    float G = t.z;

    // Handle trivial / empty tensor
    float trace = E + G;
    float det   = E * G - F * F;

    // Discriminant of characteristic polynomial
    float disc = trace * trace * 0.25 - det;
    disc = max(disc, 0.0);
    float root = sqrt(disc);

    // Eigenvalues (λ1 >= λ2)
    float lambda1 = trace * 0.5 + root;
    float lambda2 = trace * 0.5 - root;

    // We want eigenvector for λ2 (direction of least change = tangent).
    float2 v;

    // Solve (S - λ2 I) v = 0
    // (E - λ2) vx + F vy = 0
    // F vx + (G - λ2) vy = 0
    float a = E - lambda2;
    float b = F;
    float c = G - lambda2;

    // pick stable equation
    if (abs(b) > 1e-6)
    {
        // from: (E - λ2) vx + F vy = 0 → vy = -a / b * vx
        v = float2(1.0, -a / b);
    }
    else if (abs(a) > 1e-6)
    {
        // diagonal-ish: use first equation with vy = 1
        v = float2(-b / a, 1.0);
    }
    else if (abs(c) > 1e-6)
    {
        // other diagonal-ish case
        v = float2(1.0, -b / c);
    }
    else
    {
        // Completely isotropic: no preferred direction
        v = float2(0.0, 0.0);
    }

    float len = length(v);
    if (len > 1e-6)
    {
        v /= len;
        // enforce consistent orientation (optional):
        // flip so that y >= 0
        if (v.y < 0.0)
            v = -v;
    }
    else
    {
        v = float2(0.0, 0.0);
    }

    // Encode tangent direction in RG, alpha=1 so it actually shows
    return float4(v.x, v.y, 0.0, 1.0);
}
