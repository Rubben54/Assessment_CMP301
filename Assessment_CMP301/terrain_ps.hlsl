#include "lighting.hlsli"

Texture2D grassTex : register(t0);
Texture2D rockTex : register(t1);
Texture2D mudTex : register(t2);
Texture2D heightMap : register(t3);

SamplerState sampler0 : register(s0);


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
    float tessLevel : TEXCOORD6;
};


float4 main(InputType input) : SV_TARGET
{
    // Cut away everything at sea level: the flat ring around the island and the plane corners.
    if (input.islandHeight < 0.02f)
        discard;

    // Debug: colour by the tessellation factor of the patch, green = few triangles, red = many (factor 1 to 16)
    if (params.w > 0.5f)
    {
        float t = saturate((input.tessLevel - 1.0f) / 15.0f);
        return float4(lerp(float3(0.0f, 0.8f, 0.0f), float3(1.0f, 0.1f, 0.0f), t), 1.0f);
    }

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
