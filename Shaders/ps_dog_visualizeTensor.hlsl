// ps_dog_visualizeTensor.hlsl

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

    // Simple visualization: gradient magnitude approximation
    // |grad|^2 = Gx^2 + Gy^2; roughly trace of tensor
    float mag = sqrt(E + G);
    // Optional tone mapping
    float scale = 0.6; // tweak by eye
    float v = saturate(mag * scale);

    return float4(v, v, v, 0.0);
}
