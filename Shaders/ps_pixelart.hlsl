Texture2D LowResTex : register(t0);
SamplerState PointSmp : register(s0);

cbuffer PixelArtCB : register(b0)
{
    float PaletteLevels;
    float DitherStrength;
    float2 LowResTexelSize;
    float SharpenStrength;
    float3 BaseColor;
};


float luminance(float3 c)
{
    return dot(c, float3(0.299, 0.587, 0.114));
}

static const float Bayer4x4[16] = {
    0.0,  8.0,  2.0, 10.0,
   12.0,  4.0, 14.0,  6.0,
    3.0, 11.0,  1.0,  9.0,
   15.0,  7.0, 13.0,  5.0
};

struct PS_IN
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};

float3 quantizeToLevels(float3 c, float levels)
{
    // levels = number of steps per [0,1], e.g. 8
    float step = 1.0 / (levels - 1.0);
    return round(c / step) * step;
}

float3 sharpen(float2 uv, float3 c)
{
    // Sample center and 4 neighbours (low-res texel grid)
    float3 cx  = LowResTex.Sample(PointSmp, uv + float2(LowResTexelSize.x, 0)).rgb;
    float3 cxm = LowResTex.Sample(PointSmp, uv - float2(LowResTexelSize.x, 0)).rgb;
    float3 cy  = LowResTex.Sample(PointSmp, uv + float2(0, LowResTexelSize.y)).rgb;
    float3 cym = LowResTex.Sample(PointSmp, uv - float2(0, LowResTexelSize.y)).rgb;

    float k = SharpenStrength;

    // center = center * (1 + 4k)
    float centerWeight   = 1.0 + 4.0 * k;
    // neighbors = neighbors * (-k)
    float neighborWeight = -k;

    float3 sharp =
        centerWeight   * c +
        neighborWeight * (cx + cxm + cy + cym);

    return saturate(sharp);
}


float bayer4x4Threshold(int2 pixel)
{
    int x = pixel.x & 3;
    int y = pixel.y & 3;
    int index = y * 4 + x;
    return Bayer4x4[index] / 16.0; // 0..1
}

float3 applyOneColorPalette(float3 rgb, int2 pixelCoord)
{
    float gray = luminance(rgb);

    float threshold = bayer4x4Threshold(pixelCoord); // 0..1

    float levels = max(PaletteLevels, 2.0);
    float step   = 1.0 / (levels - 1.0);

    float ditherOffset =
        (threshold - 0.5) * step * DitherStrength; // -step/2 .. +step/2

    gray = saturate(gray + ditherOffset);

    float q = round(gray * (levels - 1.0)) / (levels - 1.0);

    float3 palColor = q * BaseColor;

    return palColor;
}


float4 main(PS_IN input) : SV_Target
{
    float2 uv = input.uv;
    float3 col = LowResTex.Sample(PointSmp, uv).rgb;

    col = sharpen(uv, col);

    int2 pixelCoord = int2(input.pos.xy);
    // float3 palRGB = applyOneColorPalette(col, pixelCoord);
    // return float4(palRGB, 1.0f);
    float threshold = bayer4x4Threshold(pixelCoord); // 0..1
    float maxDitherStep = 1.0 / max(PaletteLevels - 1.0, 1.0);
    float ditherAmount  = (threshold - 0.5) * maxDitherStep * DitherStrength;
    col = saturate(col + ditherAmount);

    col = quantizeToLevels(col, PaletteLevels);
    return float4(col, 1.0);
}
