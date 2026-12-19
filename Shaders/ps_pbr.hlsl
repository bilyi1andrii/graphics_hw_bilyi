#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 4

static const uint SHADOW_BASIC = 0; // no PCF, no comparison sampler
static const uint SHADOW_CMP = 1; // comparison sampler, no pcf
static const uint SHADOW_PCF_SW = 2; // software PCF
static const uint SHADOW_PCF_HW = 3; // PCF + comparison sampler

static const float PI = 3.14159265f;

struct PS_IN
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float3 inTangent  : TANGENT;
    float3 worldPos : WORLD_POSITION;
};


struct PointLight
{
    float3 position;
    float strength;
    float3 color;
    float pad1;
    float3 atten;
    float pad2;
};

struct SpotLight
{
    float3 position;
    float strength;
    float3 direction;
    float innerCos;
    float3 color;
    float outerCos;
    float3 atten;
    float pad0;
};

cbuffer CB_Frame : register(b0)
{
    float3 ambientColor;
    float ambientStrength;

    uint pointLightCount;
    uint spotLightCount;
    float shininess;
    float pad_frame0;

    float3 specularColor;
    float pad_frame1;

    float3 dirDirection;
    float dirStrength;

    float3 dirColor;
    float pad_frame2;

    PointLight pointLights[MAX_POINT_LIGHTS];

    SpotLight spotLights[MAX_SPOT_LIGHTS];

    float3 cameraPos;
}


cbuffer CB_PBRMaterial : register(b1)
{
    float3 albedoInput;
    float metallicInput;

    float3 emissiveColor;
    float emissiveStrength;

    float aoInput;
	float roughnessInput;
    float opacity;
    uint packedMetallicRoughness;

    float alphaCutoff;
}


cbuffer CB_Shadow : register(b2)
{
    uint ShadowMode;
    float DepthBias;
    float2 shadowTexelSize;

    float4x4 lightViewProj;
}

Texture2D AlbedoMap : register(t0);
Texture2D MetallicMap : register(t2);
Texture2D RoughMap : register(t3);
Texture2D AOMap : register(t4);
Texture2D NormalMap : register(t5);
Texture2D ShadowMap : register(t1);

SamplerState objSamplerState : register(s0);
SamplerState shadowSamplerState : register(s1);
SamplerComparisonState ShadowCmpSmp : register(s2);

float DistributionGGX(float3 N, float3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    return a2 / (PI * denom * denom);
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    float denom = NdotV * (1.0 - k) + k;
    return NdotV / denom;
}

float GeometrySmith(float3 N, float3 V, float3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx1 = GeometrySchlickGGX(NdotV, roughness);
    float ggx2 = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}


float3 FresnelSchlick(float cosTheta, float3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

float3 EvalPBR_Light(
    float3 N, float3 V, float3 L,
    float3 albedo, float metallic, float roughness,
    float3 F0, float3 radiance)
{
    float3 H = normalize(V + L);

    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    if (NdotL <= 0.0 || NdotV <= 0.0)
        return 0.0.xxx;

    float NDF = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    float3 F = FresnelSchlick(max(dot(H, V), 0.0), F0);

    float3 nom = NDF * G * F;
    float denom = 4.0 * NdotV * NdotL;
    float3 spec = nom / denom;

    // energy conservation:
    float3 kS = F;
    float3 kD = (1.0.xxx - kS) * (1.0 - metallic);

    float3 diffuse = kD * albedo / PI;

    return (diffuse + spec) * radiance * NdotL;
}


float ShadowCompareRaw(float2 uv, float refDepth)
{
    float mapDepth = ShadowMap.SampleLevel(shadowSamplerState, uv, 0.0f);
    return (refDepth <= mapDepth) ? 1.0f : 0.0f;
}

float PCF_SW_Box(float2 uv, float refDepth, int radiusPx)
{
    float sum = 0.0f;
    int taps = 0;
    for (int dy = -radiusPx; dy <= radiusPx; ++dy)
    {
        for (int dx = -radiusPx; dx <= radiusPx; ++dx)
        {
            float2 duv = float2(dx, dy) * shadowTexelSize;
            sum += ShadowCompareRaw(uv + duv, refDepth);
            ++taps;
        }
    }
    return sum / taps;
}

float PCF_HW_Box(float2 uv, float refDepth, int radiusPx)
{
    float sum = 0.0f;
    int taps = 0;
    for (int dy = -radiusPx; dy <= radiusPx; ++dy)
    {
        for (int dx = -radiusPx; dx <= radiusPx; ++dx)
        {
            float2 duv = float2(dx, dy) * shadowTexelSize;
            sum += ShadowMap.SampleCmpLevelZero(ShadowCmpSmp, uv + duv, refDepth);
            ++taps;
        }
    }
    return sum / taps;
}

float ShadowDirectional(float3 worldPos, float3 N)
{
    float4 lightClip = mul(float4(worldPos, 1.0f), lightViewProj);
    float3 lightNDC = lightClip.xyz / lightClip.w;

    float2 uv = lightNDC.xy * float2(0.5, -0.5) + float2(0.5, 0.5);

    if (lightNDC.x < -1.0f || lightNDC.x > 1.0f ||
        lightNDC.y < -1.0f || lightNDC.y > 1.0f ||
        lightNDC.z < 0.0f || lightNDC.z > 1.0f)
    {
        return 1.0f;
    }

    float3 l = normalize(dirDirection);
    float cmpDepth = lightNDC.z - DepthBias;

    if (ShadowMode == SHADOW_BASIC)
    {
        return ShadowCompareRaw(uv, cmpDepth);
    }
    else if (ShadowMode == SHADOW_CMP)
    {
        return ShadowMap.SampleCmpLevelZero(ShadowCmpSmp, uv, cmpDepth);
    }
    else if (ShadowMode == SHADOW_PCF_SW)
    {
        return PCF_SW_Box(uv, cmpDepth, 1);
    }
    else // SHADOW_PCF_HW
    {
        return PCF_HW_Box(uv, cmpDepth, 1);
    }



}

float4 main(PS_IN input, bool isFrontFace : SV_IsFrontFace) : SV_TARGET
{
    float3 N = normalize(input.normal);
    float3 V = normalize(cameraPos - input.worldPos);
    float3 T = normalize(input.inTangent);

    float4 albedoSample = AlbedoMap.Sample(objSamplerState, input.uv);
#ifdef ALPHA_TEST
    clip(albedoSample.a - alphaCutoff);
#endif
    float3 albedo = albedoSample.rgb;

    float metallic;
    float roughness;
    if (packedMetallicRoughness != 0)
    {
        float2 metallicRoughness = MetallicMap.Sample(objSamplerState, input.uv).bg;
        metallic = metallicRoughness.x;
        roughness = metallicRoughness.y;
    }
    else
    {
        metallic = MetallicMap.Sample(objSamplerState, input.uv).r;
        roughness = RoughMap.Sample(objSamplerState, input.uv).r;
    }
    float ao = AOMap.Sample(objSamplerState, input.uv).r;

    float3 B = normalize(cross(N, T));

    float3 normalSample = NormalMap.Sample(objSamplerState, input.uv).xyz;
    normalSample = normalSample * 2.0f - 1.0f;

    // normalSample.y = -normalSample.y;
    float3x3 TBN = float3x3(T, B, N);
    float3 N_world = normalize(mul(normalSample, TBN));
    N = isFrontFace ? N_world : -N_world;

    metallic = saturate(metallic);
    roughness = saturate(roughness);
    ao = saturate(ao);

    float3 F0 = lerp(float3(0.04, 0.04, 0.04), albedo, metallic);

    float3 Lo = 0.0.xxx;

    float shadow = ShadowDirectional(input.worldPos, N);

    if (dirStrength > 0.0)
    {
        float3 L = normalize(-dirDirection);
        float3 radiance = dirColor * dirStrength * shadow;
        Lo += EvalPBR_Light(N, V, L, albedo, metallic, roughness, F0, radiance);
    }

    for (uint i = 0; i < pointLightCount && i < MAX_POINT_LIGHTS; i++)
    {
        float3 L = normalize(pointLights[i].position - input.worldPos);
        float dist = distance(pointLights[i].position, input.worldPos);
        float att =
            1.0 / (pointLights[i].atten.x +
                   pointLights[i].atten.y * dist +
                   pointLights[i].atten.z * dist * dist);

        float radiance = pointLights[i].color * pointLights[i].strength * att;
        Lo += EvalPBR_Light(N, V, L, albedo, metallic, roughness, F0, radiance);
    }

    for (uint j = 0; j < spotLightCount && j < MAX_SPOT_LIGHTS; j++)
    {
        float3 L = normalize(spotLights[j].position - input.worldPos);
        float dist = distance(spotLights[j].position, input.worldPos);
        float att =
            1.0 / (spotLights[j].atten.x +
                   spotLights[j].atten.y * dist +
                   spotLights[j].atten.z * dist * dist);

        float theta = dot(normalize(spotLights[j].direction), -L);

        float denom = spotLights[j].innerCos - spotLights[j].outerCos;
        float t = max((theta - spotLights[j].outerCos) / denom, 0);

        float3 radiance = spotLights[j].color * spotLights[j].strength * att * t;
        Lo += EvalPBR_Light(N, V, L, albedo, metallic, roughness, F0, radiance);
    }

    float3 ambient = ambientColor * ambientStrength * albedo * ao;


    float3 color = ambient + Lo;

    return float4(color, opacity);

}