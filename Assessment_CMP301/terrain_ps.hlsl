// Three lights: 0 = directional sun (orthographic shadow map), 1..2 = spot lights (perspective shadow maps).

Texture2D grassTex : register(t0);
Texture2D rockTex : register(t1);
Texture2D mudTex : register(t2);
Texture2D heightMap : register(t3);

Texture2D shadowMap0 : register(t4);   // sun
Texture2D shadowMap1 : register(t5);   // spot 1
Texture2D shadowMap2 : register(t6);   // spot 2

SamplerState sampler0 : register(s0);
SamplerState shadowSampler : register(s1);

#define SPOT_NEAR 10.0f
#define SPOT_FAR 300.0f

struct LightData
{
    float4 diffuse;     // colour * intensity (zero when the light is switched off)
    float4 position;    // xyz = position (spot lights)
    float4 direction;   // xyz = normalised direction, w = cos(cone half angle) for spots
};

cbuffer LightBuffer : register(b0)
{
    float4 ambientColour;
    float4 params;      // x = debugNormals, y = sun shadow bias, z = spot shadow bias (world units), w = unused
    LightData lights[3];
};

struct InputType
{
    float4 position : SV_POSITION;
    float4 lightViewPos0 : TEXCOORD2;
    float4 lightViewPos1 : TEXCOORD3;
    float4 lightViewPos2 : TEXCOORD4;
    float3 worldPos : TEXCOORD5;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float islandHeight : TEXCOORD1;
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


float sunShadow(Texture2D sMap, float4 lvp, float bias)   
{
    float2 uv = getProjectiveCoords(lvp);
    if (!hasDepthData(uv))
        return 1.0f;
    float mapDepth = sMap.Sample(shadowSampler, uv).r;
    float myDepth = lvp.z / lvp.w - bias;
    return (myDepth > mapDepth) ? 0.0f : 1.0f;
}

float linearDepth(float z)
{
    return SPOT_NEAR * SPOT_FAR / (SPOT_FAR - z * (SPOT_FAR - SPOT_NEAR));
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

float4 main(InputType input) : SV_TARGET
{
    // Cut away everything at sea level: the flat ring around the island and the plane corners.
    if (input.islandHeight < 0.02f)
        discard;

    if (params.x > 0.5f)
        return float4(normalize(input.normal) * 0.5f + 0.5f, 1.0f);

    float2 tiled = input.tex * 48.0f;
    float4 grass = grassTex.Sample(sampler0, tiled);
    float4 rock = rockTex.Sample(sampler0, tiled);
    float4 mud = mudTex.Sample(sampler0, tiled);

    float mudMask = heightMap.Sample(sampler0, input.tex).g;
    float slope = 1.0f - normalize(input.normal).y;
    float rockW = max(smoothstep(0.12f, 0.35f, slope),
                    smoothstep(0.30f, 0.50f, input.islandHeight));

    float4 ground = lerp(lerp(grass, mud, mudMask), rock, rockW);

    float3 n = normalize(input.normal);

    float3 lighting = ambientColour.rgb;
    lighting += sunLight(lights[0], n, sunShadow(shadowMap0, input.lightViewPos0, params.y));
    lighting += spotLight(lights[1], n, input.worldPos, spotShadow(shadowMap1, input.lightViewPos1, params.z));
    lighting += spotLight(lights[2], n, input.worldPos, spotShadow(shadowMap2, input.lightViewPos2, params.z));

    return float4(saturate(lighting), 1.0f) * ground;
}
