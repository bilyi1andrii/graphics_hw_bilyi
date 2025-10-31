#define MAX_DIR_LIGHTS 4
#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 4

struct PS_IN
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 inNormal : NORMAL;
    float3 inWorldPos : WORLD_POSITION;
};

struct DirectionalLight
{
    float3 dir;
    float strength;
    float3 color;
    float pad0;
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
    uint dirLightCount;
    uint pointLightCount;
    uint spotLightCount;
    float cbframe_pad;
}

cbuffer CB_DirectionalLights : register(b1)
{
    DirectionalLight dirLights[MAX_DIR_LIGHTS];
}

cbuffer CB_PointLights : register(b2)
{
    PointLight pointLights[MAX_POINT_LIGHTS];
}

cbuffer CB_SpotLights : register(b3)
{
    SpotLight spotLights[MAX_SPOT_LIGHTS];
}


Texture2D objTexture : register(t0);
SamplerState objSamplerState : register(s0);


float3 CalcDirectional(DirectionalLight L, float3 N)
{
    float3 l = normalize(L.dir);
    float ndotl = max(dot(N, -l), 0.0);
    return ndotl * L.color * L.strength;
}

float3 CalcPoint(PointLight L, float3 N, float3 P)
{
    float3 vtol = normalize(L.position - P);
    float ndotl = max(dot(N, vtol), 0.0);
    float dist = distance(L.position, P);

    float att = 1.0 / (L.atten.x + L.atten.y * dist + L.atten.z * dist * dist);

    return ndotl * L.color * (L.strength * att);
}

float3 CalcSpot(SpotLight L, float3 N, float3 P)
{
    float3 vtol = normalize(L.position - P);
    float dist = distance(L.position, P);

    float ndotl = max(dot(N, vtol), 0.0);

    float att = 1.0 / (L.atten.x + L.atten.y * dist + L.atten.z * dist * dist);

    float theta = dot(normalize(L.direction), -vtol);

    float denom = L.innerCos - L.outerCos;
    float t = (theta - L.outerCos) / denom;

    return ndotl * att * t * L.color * L.strength;
}



float4 main(PS_IN input) : SV_TARGET
{
    float3 sampleColor = objTexture.Sample(objSamplerState, input.uv);
    float3 lighting = ambientColor * ambientStrength;

    for (uint i = 0; i < dirLightCount && i < MAX_DIR_LIGHTS; i++)
    {
        lighting += CalcDirectional(dirLights[i], input.inNormal);
    }

    for (uint j = 0; j < pointLightCount && j < MAX_POINT_LIGHTS; j++)
    {
        lighting += CalcPoint(pointLights[j], input.inNormal, input.inWorldPos);
    }

    for (uint k = 0; k < spotLightCount && k < MAX_SPOT_LIGHTS; k++)
    {
        lighting += CalcSpot(spotLights[k], input.inNormal, input.inWorldPos);
    }


    float3 finalColor = sampleColor * lighting;

    return float4(finalColor, 1.0);

}