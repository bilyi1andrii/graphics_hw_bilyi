struct PS_INPUT
{
    float4 inPosition : SV_POSITION;
    float3 inColor : COLOR;
};

float4 main(PS_INPUT input) : SV_TARGET
{
    return float4(1.0f, 1.0f, 0.0f, 1.0f);
}