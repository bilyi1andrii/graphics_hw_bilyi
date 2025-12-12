// ps_dog_finalXDoG.hlsl

Texture2D InputTex : register(t0); // tonemapped or base color (optional, currently unused)
Texture2D EdgeTex  : register(t1); // DoG/LIC scalar in .r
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

    // Reused as linear shaping for DoG -> grayscale
    float  Phi;       // "contrast"
    float  Epsilon;   // "offset"
    int    RadiusE;
    int    RadiusM;

    // Palette controls
    float  PaletteLevels;   // e.g. 4, 8, 16
    float  DitherStrength;  // 0..1
    float MidTone;
    float PaperBlend;
};

// Bayer 4x4 matrix
static const float Bayer4x4[16] = {
     0.0,  8.0,  2.0, 10.0,
    12.0,  4.0, 14.0,  6.0,
     3.0, 11.0,  1.0,  9.0,
    15.0,  7.0, 13.0,  5.0
};

float bayer4x4Threshold(int2 pixel)
{
    int x = pixel.x & 3;
    int y = pixel.y & 3;
    int index = y * 4 + x;
    return Bayer4x4[index] / 16.0; // 0..1
}

// Quantize scalar v in [0,1] to N levels
float quantizeScalar(float v, float levels)
{
    levels = max(levels, 2.0);
    float step = 1.0 / (levels - 1.0);
    return round(v * (levels - 1.0)) / (levels - 1.0);
}

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};

float4 main(VS_OUT i) : SV_TARGET
{
    // 1) Read DoG/LIC response
    float D = EdgeTex.Sample(LinearSmp, i.uv).r;
	float3 baseColor = InputTex.Sample(LinearSmp, i.uv).rgb;

    // 2) Map DoG value D -> base grayscale v in [0,1]
    //    tweak Phi / Epsilon and optional inversion to taste
    float v = 0.5 - (D - Epsilon) * Phi;
    v = saturate(v);

    // If edges are inverted (white lines, dark bg), flip:
    // v = 1.0 - v;

    // 3) Bayer 4x4 dithering + scalar quantization
    int2 pixelCoord = int2(i.pos.xy);

    float levels = max(PaletteLevels, 2.0);
    float step   = 1.0 / (levels - 1.0);

    float threshold = bayer4x4Threshold(pixelCoord); // 0..1
    float ditherOffset =
        (threshold - 0.5) * step * DitherStrength;   // -step/2..+step/2

    v = saturate(v + ditherOffset);

    float q = quantizeScalar(v, levels); // quantized 0..1

    // 4) Direct grayscale output
    // If you want darker edges => use 1 - q
    float g = 1.0 - q;   // dark edges, bright background
    // float g = q;       // bright edges, dark background
    // float3 finalColor = baseColor * g; // g = grayscale edge mask

    // float3 finalColor = baseColor - (1.0 - g); // darken by edge strength
    // finalColor = saturate(finalColor);

    // float3 finalColor = lerp(baseColor, float3(0,0,0), 1.0 - g);

    // return float4(finalColor, 1.0);
    return float4(g, g, g, 1.0f);

}
