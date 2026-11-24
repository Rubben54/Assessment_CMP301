// Terrain pixel shader
// Calculate diffuse lighting for a single directional light (also texturing)

Texture2D grassTex : register(t0);
Texture2D rockTex : register(t1);
Texture2D mudTex : register(t2);
Texture2D heightMap : register(t3);

SamplerState sampler0 : register(s0);

cbuffer LightBuffer : register(b0)
{
    float4 ambientColour;
    float4 diffuseColour;
    float3 lightDirection;
    float debugNormals;
};

struct InputType
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float islandHeight : TEXCOORD1;
};

// Calculate lighting intensity based on direction and normal. Combine with light colour.
float4 calculateLighting(float3 lightDirection, float3 normal, float4 diffuse)
{
    float intensity = saturate(dot(normal, lightDirection));
    float4 colour = saturate(ambientColour + diffuse * intensity);
    return colour;
}

float4 main(InputType input) : SV_TARGET
{
    // Cut away everything at sea level: the flat ring around the island and the plane corners.
    // The height map is 0 outside the island, so no circle test is needed.
    if (input.islandHeight < 0.02f)
        discard;

    if (debugNormals > 0.5f)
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
    
    float4 lightColour;

    lightColour = calculateLighting(-lightDirection, input.normal, diffuseColour);
	
    return lightColour * ground;
}