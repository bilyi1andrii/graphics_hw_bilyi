Texture2D InputTex : register(t0);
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

float4 main(VS_OUT i) : SV_TARGET
{
    float2 texel = TexelSize;

    // 3x3 neighbourhood
    float3 c00 = InputTex.Sample(LinearSmp, i.uv + texel * float2(-1,-1)).rgb;
    float3 c10 = InputTex.Sample(LinearSmp, i.uv + texel * float2( 0,-1)).rgb;
    float3 c20 = InputTex.Sample(LinearSmp, i.uv + texel * float2( 1,-1)).rgb;

    float3 c01 = InputTex.Sample(LinearSmp, i.uv + texel * float2(-1, 0)).rgb;
    float3 c11 = InputTex.Sample(LinearSmp, i.uv + texel * float2( 0, 0)).rgb;
    float3 c21 = InputTex.Sample(LinearSmp, i.uv + texel * float2( 1, 0)).rgb;

    float3 c02 = InputTex.Sample(LinearSmp, i.uv + texel * float2(-1, 1)).rgb;
    float3 c12 = InputTex.Sample(LinearSmp, i.uv + texel * float2( 0, 1)).rgb;
    float3 c22 = InputTex.Sample(LinearSmp, i.uv + texel * float2( 1, 1)).rgb;

    float l00 = luminance(c00);
    float l10 = luminance(c10);
    float l20 = luminance(c20);
    float l01 = luminance(c01);
    float l11 = luminance(c11);
    float l21 = luminance(c21);
    float l02 = luminance(c02);
    float l12 = luminance(c12);
    float l22 = luminance(c22);

    // Sobel
    float Gx = (l20 + 2*l21 + l22) - (l00 + 2*l01 + l02);
    float Gy = (l02 + 2*l12 + l22) - (l00 + 2*l10 + l20);

    float E = Gx * Gx;
    float F = Gx * Gy;
    float G = Gy * Gy;

    // Just visualize for now (normalized a bit)
    // float scale = 0.1; // tweak live if needed
    // float3 vis = float3(E, F, G) * scale;

    // return float4(vis, 1.0);
    return float4(E, F, G, 1.0);
}