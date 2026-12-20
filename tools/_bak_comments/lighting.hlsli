#ifndef LIGHTING_HLSLI
#define LIGHTING_HLSLI

#define SPOT_NEAR 10.0f
#define SPOT_FAR 300.0f

Texture2D shadowMap0 : register(t4); 
Texture2D shadowMap1 : register(t5); 
Texture2D shadowMap2 : register(t6);

SamplerState shadowSampler : register(s1);

struct LightData
{
    float4 diffuse; // colour * intensity (zero when the light is switched off)
    float4 position; // xyz = position (spot lights)
    float4 direction; // xyz = normalised direction, w = cos(cone half angle) for spots
};

cbuffer LightBuffer : register(b0)
{
    float4 ambientColour;
    float4 params; // x = debugNormals, y = sun shadow bias, z = spot shadow bias (world units), w = debug tessellation colours (terrain only)
    LightData lights[3];
};

float2 getProjectiveCoords(float4 lvp)
{
    float2 uv = lvp.xy / lvp.w;
    uv *= float2(0.5f, -0.5f);
    uv += 0.5f;
    return uv;
}
bool hasDepthData(float2 uv)
{
    return uv.x >= 0 && uv.x <= 1 && uv.y >= 0 && uv.y <= 1;
}

float linearDepth(float z)
{
    return SPOT_NEAR * SPOT_FAR / (SPOT_FAR - z * (SPOT_FAR - SPOT_NEAR));
}
float sunShadow(Texture2D sMap, float4 lvp, float bias)
{
    float2 uv = getProjectiveCoords(lvp);
    if (!hasDepthData(uv))
        return 1.0f;
    float mapDepth = sMap.Sample(shadowSampler, uv).r;
    float myDepth = lvp.z / lvp.w - bias;
    return (myDepth > mapDepth) ? 0.0f : 1.0f;
}
float spotShadow(Texture2D sMap, float4 lvp, float bias)
{
    if (lvp.w <= 0.0f)
        return 0.0f;
    float2 uv = getProjectiveCoords(lvp);
    if (!hasDepthData(uv))
        return 1.0f;
    float mapDepth = linearDepth(sMap.Sample(shadowSampler, uv).r);
    float myDepth = linearDepth(lvp.z / lvp.w);
    return (myDepth - bias > mapDepth) ? 0.0f : 1.0f;
}


float3 sunLight(LightData l, float3 n, float shadow)
{
    float intensity = saturate(dot(n, -l.direction.xyz));
    return l.diffuse.rgb * intensity * shadow;
}
float3 spotLight(LightData l, float3 n, float3 worldPos, float shadow)
{
    float3 toLight = l.position.xyz - worldPos;
    float dist = length(toLight);
    float3 L = toLight / dist;
    float diffuse = saturate(dot(n, L));
    float cone = smoothstep(l.direction.w, l.direction.w + 0.1f, dot(-L, l.direction.xyz));
    float atten = 1.0f / (1.0f + 0.0002f * dist * dist);
    return l.diffuse.rgb * diffuse * cone * atten * shadow;
}

#endif

