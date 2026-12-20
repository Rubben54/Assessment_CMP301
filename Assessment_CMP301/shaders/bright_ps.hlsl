// BLOOM, PASS 1: BRIGHT PASS  (to be written by Ruben)
// Input : t0 = the finished scene (render texture, float)
// Output: only the bright parts of the scene (everything else black), drawn into a HALF size texture
Texture2D sceneTexture : register(t0);
SamplerState sampler0 : register(s0);

cbuffer PostBuffer : register(b0)
{
    float4 p0;   // x = threshold, y = knee (width of the soft transition), zw unused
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
    float4 colour = sceneTexture.Sample(sampler0, input.tex);
    float4 luminance = dot(colour.rgb, float3(0.299, 0.587, 0.114));
    
    float3 pixelAmount = smoothstep(p0.x, p0.x + p0.y, luminance);
   

    return float4(colour.rgb * pixelAmount, colour.a);
}
