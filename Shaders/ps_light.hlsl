#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 4

static const uint SHADOW_BASIC = 0; // no PCF, no comparison sampler
static const uint SHADOW_CMP = 1; // comparison sampler, no pcf
static const uint SHADOW_PCF_SW = 2; // software PCF
static const uint SHADOW_PCF_HW = 3; // PCF + comparison sampler

struct PS_IN
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 inNormal : NORMAL;
    float3 inWorldPos : WORLD_POSITION;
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
}

cbuffer CB_DirectionalLight : register(b1)
{
    float3 dirDirection;
    float dirStrength;
    float3 dirColor;
    float pad0;
}

cbuffer CB_PointLights : register(b2)
{
    PointLight pointLights[MAX_POINT_LIGHTS];
}

cbuffer CB_SpotLights : register(b3)
{
    SpotLight spotLights[MAX_SPOT_LIGHTS];
}

cbuffer CB_CameraPosition : register(b4)
{
    float3 cameraPos;
    float camera_pad;
}

cbuffer CB_Material : register(b5)
{
    float3 emissiveColor;
    float emissiveStrength;
	float materialOpacity;
}

cbuffer CB_LightVP : register(b6)
{
    float4x4 lightViewProj;
}

cbuffer CB_ShadowSettings : register(b7)
{
    uint ShadowMode;
    float DepthBias;
    float2 shadowTexelSize;
}

Texture2D objTexture : register(t0);
SamplerState objSamplerState : register(s0);

Texture2D ShadowMap : register(t1);
SamplerState ShadowPointSmp : register(s1);

SamplerComparisonState ShadowCmpSmp : register(s2);


float3 CalcDirectional(float3 N, float3 VD)
{
    float3 l = normalize(dirDirection);
    float ndotl = max(dot(N, -l), 0.0);

    float3 H = normalize(-l + VD);

    float specular = pow(max(dot(N, H), 0.0), shininess);
    return dirColor * dirStrength * (specular * specularColor + ndotl);
}

float3 CalcPoint(PointLight L, float3 N, float3 WP, float3 VD)
{
    float3 vtol = normalize(L.position - WP);
    float ndotl = max(dot(N, vtol), 0.0);
    float dist = distance(L.position, WP);

    float3 H = normalize(vtol + VD);
    float specular = pow(max(dot(N, H), 0.0), shininess);


    float att = 1.0 / (L.atten.x + L.atten.y * dist + L.atten.z * dist * dist);

    return att * L.color * L.strength * (ndotl + specular * specularColor);
}

float3 CalcSpot(SpotLight L, float3 N, float3 WP, float3 VD)
{
    // Vector to light
    float3 vtol = normalize(L.position - WP);

    // Distance to light
    float dist = distance(L.position, WP);

    // How much aligned to light
    float ndotl = max(dot(N, vtol), 0.0);

    // Half vector + specular
    float3 H = normalize(vtol + VD);
    float specular = pow(max(dot(N, H), 0.0), shininess);

    // How intensity changes with distance
    float att = 1.0 / (L.atten.x + L.atten.y * dist + L.atten.z * dist * dist);

    // Is pixel inside the viewing frustrum of a spotlight?
    float theta = dot(normalize(L.direction), -vtol);

    // Smooth on edges
    float denom = L.innerCos - L.outerCos;
    float t = max((theta - L.outerCos) / denom, 0);

    return att * t * L.color * L.strength * (ndotl + specular * specularColor);
}


float ShadowBias(float3 N, float3 lightDir)
{
    return DepthBias;
}

float ShadowCompareRaw(float2 uv, float refDepth)
{
    float mapDepth = ShadowMap.SampleLevel(ShadowPointSmp, uv, 0.0f);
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
    float cmpDepth = lightNDC.z - ShadowBias(N, l);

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
        return PCF_SW_Box(uv, cmpDepth, /*radiusPx=*/1);
    }
    else // SHADOW_PCF_HW
    {
        return PCF_HW_Box(uv, cmpDepth, /*radiusPx=*/1);
    }



}

float4 main(PS_IN input) : SV_TARGET
{
	float4 tex = objTexture.Sample(objSamplerState, input.uv);

    float3 sampleColor = tex.rgb;

    float3 N = normalize(input.inNormal);
    float3 V = normalize(cameraPos - input.inWorldPos);

    float3 lighting = ambientColor * ambientStrength;

    float shadow = ShadowDirectional(input.inWorldPos, N);

    lighting += shadow * CalcDirectional(N, V);

    for (uint j = 0; j < pointLightCount && j < MAX_POINT_LIGHTS; j++)
    {
        lighting += CalcPoint(pointLights[j], N, input.inWorldPos, V);
    }

    for (uint k = 0; k < spotLightCount && k < MAX_SPOT_LIGHTS; k++)
    {
        lighting += CalcSpot(spotLights[k], N, input.inWorldPos, V);
    }


    float3 finalColor = sampleColor * lighting;

    return float4(finalColor, materialOpacity);

}