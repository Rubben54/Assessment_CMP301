// Domain shader of the tessellated terrain for the shadow depth passes (sun and spot lights): same placement of the
// vertices as terrain_ds.hlsl, but only the position in the light's clip space is needed. It uses terrain_vs.hlsl
// and terrain_hs.hlsl too, so the terrain in a shadow map has the same triangles as the one the camera sees.

Texture2D heightMap : register(t0);
SamplerState heightMapSampler : register(s0);

cbuffer DepthBuffer : register(b0)
{
    matrix worldMatrix;
    matrix lightView;
    matrix lightProjectionMatrix;
};

cbuffer TerrainBuffer : register(b1)
{
    float heightScale;
    float3 padding;
};

struct ConstantOutput
{
    float edges[4] : SV_TessFactor;
    float inside[2] : SV_InsideTessFactor;
};

struct DomainInput
{
    float3 position : POSITION;
    float2 tex : TEXCOORD0;
};

struct OutputType
{
    float4 position : SV_POSITION;
};

[domain("quad")]
OutputType main(ConstantOutput input, float2 uvwCoord : SV_DomainLocation, const OutputPatch<DomainInput, 4> patch)
{
    OutputType output;
    
    float u = uvwCoord.x;
    float v = uvwCoord.y;
    
    float3 pos0 = patch[0].position;
    float3 pos1 = patch[1].position;
    float3 pos2 = patch[2].position;
    float3 pos3 = patch[3].position;
    
    float2 tex0 = patch[0].tex;
    float2 tex1 = patch[1].tex;
    float2 tex2 = patch[2].tex;
    float2 tex3 = patch[3].tex;

    float3 v1 = lerp(pos0, pos1, v);
    float3 v2 = lerp(pos3, pos2, v);
    float3 localPos = lerp(v1, v2, u);

    float2 vt1 = lerp(tex0, tex1, v);
    float2 vt2 = lerp(tex3, tex2, v);
    float2 tex = lerp(vt1, vt2, u);

    float height = heightMap.SampleLevel(heightMapSampler, tex, 0).r * heightScale;
    float4 position = float4(localPos, 1.0f);
    position.y += height;

    output.position = mul(position, worldMatrix);
    output.position = mul(output.position, lightView);
    output.position = mul(output.position, lightProjectionMatrix);

    return output;
}
