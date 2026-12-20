// FINAL PASS: scene + bloom, then vignette  (to be written by Ruben)
// t0 = the finished scene (full size), t1 = the blurred bright pass (HALF size, the linear sampler enlarges it)
Texture2D sceneTexture : register(t0);
Texture2D bloomTexture : register(t1);
SamplerState sampler0 : register(s0);

cbuffer PostBuffer : register(b0)
{
    float4 p0;   // x = bloom on (1/0), y = bloom intensity, z = vignette on (1/0), w = vignette strength
    float4 p1;   // x = vignette radius (where the darkening starts), y = screen width, z = screen height, w unused
};

struct InputType
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
};

float4 main(InputType input) : SV_TARGET
{
    float3 colour = sceneTexture.Sample(sampler0, input.tex).rgb;
    float3 bloom = (float3)bloomTexture.Sample(sampler0, input.tex).rgb;

    if (p0.x > 0.5f) 
    {
        colour += bloom * p0.y;
    }
    
    float2 offset = (input.tex - 0.5) * float2(p1.y / p1.z, 1.0f);
    float distance = length(offset);
    
    if (p0.z > 0.5f)
    {
        colour *= 1.0 - p0.w * smoothstep(p1.x, p1.x + 0.1f, distance);
    }
    
    colour = saturate(colour);
    
    return float4(colour, 1.0f);
}
