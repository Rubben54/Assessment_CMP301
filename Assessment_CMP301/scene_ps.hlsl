#include "lighting.hlsli"
Texture2D texture0 : register(t0);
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
};

float4 main(InputType input) : SV_TARGET
{
    float3 n = normalize(input.normal);
    
    float3 lighting = ambientColour.rgb;
    
    lighting += sunLight(lights[0], n, sunShadow(shadowMap0, input.lightViewPos0, params.y));
    lighting += spotLight(lights[1], n, input.worldPos, spotShadow(shadowMap1, input.lightViewPos1, params.z));
    lighting += spotLight(lights[2], n, input.worldPos, spotShadow(shadowMap2, input.lightViewPos2, params.z));
    
    float4 tex = texture0.Sample(sampler0, input.tex);
    if (tex.a < 0.5f)
        discard;   // cut-out foliage (leaf textures are mostly transparent)

    return float4(saturate(lighting), 1.0f) * tex;
}