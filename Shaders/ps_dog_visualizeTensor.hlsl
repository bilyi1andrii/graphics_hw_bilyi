Texture2D TensorTex : register(t0);
SamplerState LinearSmp : register(s0);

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

    float mag = sqrt(E + G);

    float scale = 0.6;
    float v = saturate(mag * scale);

    return float4(v, v, v, 1.0);
}
