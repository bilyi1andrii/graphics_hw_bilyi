// ps_dog_visualizeETF.hlsl

Texture2D ETFTex : register(t0);
SamplerState LinearSmp : register(s0);

struct VS_OUT
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD;
};

float4 main(VS_OUT i) : SV_TARGET
{
    float4 t = ETFTex.Sample(LinearSmp, i.uv);
    float2 v = t.xy; // tangent direction

    // Map [-1, 1] -> [0, 1] for display
    float2 col = v * 0.5 + 0.5;

    // if zero vector, show gray
    float len = length(v);
    if (len < 1e-3)
    {
        col = float2(0.5, 0.5);
    }

    return float4(col.x, col.y, 1.0 - col.y, 1.0); // some fun mapping
}
