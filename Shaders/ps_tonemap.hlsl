cbuffer CB_Tonemap : register(b0)
{
    int   TonemapMode;   // 0 = none, 1=sRGB, 2=ACES, ...
    float Exposure;      // linear (we'll pass pow(2, EV) from CPU)
    float Gamma;         // 2.2
};

Texture2D HDRTexture : register(t0);
SamplerState LinearSampler : register(s0);

float3 ApplyGamma(float3 color, float gamma)
{
    color = saturate(color);
    return pow(color, 1.0f / gamma);
}


float3 Reinhard(float3 color, float exposure, float gamma)
{
    color *= exposure;
    color = color / (1.0f + color);
    return ApplyGamma(color, gamma);
}

// Reinhard luminance-based
float3 ReinhardLuma(float3 color, float exposure, float gamma)
{
    color *= exposure;

    float3 lumaWeights = float3(0.2126f, 0.7152f, 0.0722f);
    float  luma = dot(color, lumaWeights);

    float  white = 2.0f; // from your GLSL
    float  toneMappedLuma = luma * (1.0f + luma / (white * white)) / (1.0f + luma);

    // avoid division by zero
    if (luma > 0.0f)
        color *= toneMappedLuma / luma;

    return ApplyGamma(color, gamma);
}

// RomBinDaHouse
float3 RomBinDaHouse(float3 color, float exposure, float gamma)
{
    color *= exposure;
    color = exp(-1.0f / (2.72f * color + 0.15f));
    return ApplyGamma(color, gamma);
}

// Filmic (Hable-ish)
float3 Filmic(float3 color, float exposure, float gamma)
{
    color *= exposure;
    color = max(color - 0.004f, 0.0f);
    color = (color * (6.2f * color + 0.5f)) / (color * (6.2f * color + 1.7f) + 0.06f);
    color = saturate(color);
    return color;
}

// Uncharted 2
float3 Uncharted2(float3 color, float exposure, float gamma)
{
    float A = 0.15f;
    float B = 0.50f;
    float C = 0.10f;
    float D = 0.20f;
    float E = 0.02f;
    float F = 0.30f;
    float W = 11.2f;

    color *= exposure;

    float3 nom   = color * (A * color + C * B) + D * E;
    float3 denom = color * (A * color + B) + D * F;
    color = nom / denom - E / F;

    float whiteNom   = W * (A * W + C * B) + D * E;
    float whiteDenom = W * (A * W + B) + D * F;
    float white      = whiteNom / whiteDenom - E / F;

    color /= white;
    return ApplyGamma(color, gamma);
}

// ACES (fitted)

static const float3x3 ACESInputMat = float3x3(
    0.59719f, 0.35458f, 0.04823f,
    0.07600f, 0.90834f, 0.01566f,
    0.02840f, 0.13383f, 0.83777f
);

static const float3x3 ACESOutputMat = float3x3(
     1.60475f, -0.53108f, -0.07367f,
    -0.10208f,  1.10813f, -0.00605f,
    -0.00327f, -0.07276f,  1.07602f
);

float3 RRTAndODTFit(float3 v)
{
    float3 a = v * (v + 0.0245786f) - 0.000090537f;
    float3 b = v * (0.983729f * v + 0.4329510f) + 0.238081f;
    return a / b;
}

float3 ACESFitted(float3 color, float exposure, float gamma)
{
    color *= exposure;

    color = mul(color, ACESInputMat);

    color = RRTAndODTFit(color);

    color = mul(color, ACESOutputMat);
    color = saturate(color);
	float3 WhiteBalance = float3(1.3, 1.00, 1.3); // slightly boost R and B
	color *= WhiteBalance;
    return ApplyGamma(color, gamma);
}

// Plain sRGB gamma (no tone mapping)
float3 SRGBOnly(float3 color, float exposure, float gamma)
{
    color *= exposure;
    return ApplyGamma(color, gamma);
}



struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};


float4 main(VS_OUT input) : SV_TARGET
{
    // sample HDR color (linear space)
    float3 hdrColor = HDRTexture.Sample(LinearSampler, input.uv).rgb;

    // tone mapping
    float3 color = hdrColor;

    float luma = dot(hdrColor, float3(0.2126, 0.7152, 0.0722));

    // Mode mapping:
    // 0 = None (just clamp)
    // 1 = sRGB gamma only
    // 2 = ACES
    // 3 = Uncharted2
    // 4 = Filmic
    // 5 = Reinhard
    // 6 = ReinhardLuma
    // 7 = RomBinDaHouse

    if (TonemapMode == 0)
    {
        // Optional: just linear -> sRGB
        // color = SRGBOnly(color, Exposure, Gamma);
    }
    else if (TonemapMode == 1)
    {
        color = SRGBOnly(color, Exposure, Gamma);
    }
    else if (TonemapMode == 2)
    {
        color = ACESFitted(color, Exposure, Gamma);
    }
    else if (TonemapMode == 3)
    {
        color = Uncharted2(color, Exposure, Gamma);
    }
    else if (TonemapMode == 4)
    {
        color = Filmic(color, Exposure, Gamma);
    }
    else if (TonemapMode == 5)
    {
        color = Reinhard(color, Exposure, Gamma);
    }
    else if (TonemapMode == 6)
    {
        color = ReinhardLuma(color, Exposure, Gamma);
    }
    else if (TonemapMode == 7)
    {
        color = RomBinDaHouse(color, Exposure, Gamma);
    }

    return float4(color, 1.0f);
}
