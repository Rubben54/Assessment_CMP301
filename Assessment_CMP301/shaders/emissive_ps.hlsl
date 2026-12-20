// Emissive surface (lamp wax): texture * colour * intensity, no lighting.
// The result is allowed to go above 1.0 (render textures are float), which is what lets the bloom bright pass pick the lamps up.
Texture2D texture0 : register(t0);
SamplerState sampler0 : register(s0);

cbuffer PostBuffer : register(b0)
{
    float4 p0;   // rgb = emitted colour, w = intensity
    float4 p1;   // unused
};

struct InputType
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
};

float4 main(InputType input) : SV_TARGET
{
    float4 tex = texture0.Sample(sampler0, input.tex);
    return float4(tex.rgb * p0.rgb * p0.w, 1.0f);
}
