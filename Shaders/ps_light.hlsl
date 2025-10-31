#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 4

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
}

Texture2D objTexture : register(t0);
SamplerState objSamplerState : register(s0);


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



float4 main(PS_IN input) : SV_TARGET
{
    float3 sampleColor = objTexture.Sample(objSamplerState, input.uv);
    float3 lighting = ambientColor * ambientStrength;

    float3 viewDir = normalize(cameraPos - input.inWorldPos);

    lighting += CalcDirectional(input.inNormal, viewDir);

    for (uint j = 0; j < pointLightCount && j < MAX_POINT_LIGHTS; j++)
    {
        lighting += CalcPoint(pointLights[j], input.inNormal, input.inWorldPos, viewDir);
    }

    for (uint k = 0; k < spotLightCount && k < MAX_SPOT_LIGHTS; k++)
    {
        lighting += CalcSpot(spotLights[k], input.inNormal, input.inWorldPos, viewDir);
    }


    float3 finalColor = sampleColor * lighting;

    finalColor += emissiveColor * emissiveStrength;

    return float4(finalColor, 1.0);

}