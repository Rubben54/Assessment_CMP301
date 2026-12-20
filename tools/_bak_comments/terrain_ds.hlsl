// Domain shader of the tessellated terrain, main pass. The tessellator gives every new vertex a domain location
// (u, v) inside the patch; this shader places it: interpolation of the control points, displacement by the height
// map, normal, and the positions in light space that the old vertex shader produced.

Texture2D heightMap : register(t0);
SamplerState heightMapSampler : register(s0);

cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
    matrix lightViewMatrix[3];        // 0 = sun, 1..2 = spot lights
    matrix lightProjectionMatrix[3];
};

cbuffer TerrainBuffer : register(b1)
{
    float heightScale;
    float uvStep;
    float cellSize;
    float padding;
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
    float4 lightViewPos0 : TEXCOORD2;
    float4 lightViewPos1 : TEXCOORD3;
    float4 lightViewPos2 : TEXCOORD4;
    float3 worldPos : TEXCOORD5;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float islandHeight : TEXCOORD1;
    float tessLevel : TEXCOORD6;     // average tessellation factor of this patch (debug colours in terrain_ps)
};

float SampleHeight(float2 uv)
{
    return heightMap.SampleLevel(heightMapSampler, uv, 0).r * heightScale;
}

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

    float4 position = float4(localPos, 1.0f);
    position.y += SampleHeight(tex);

    float4 worldPos = mul(position, worldMatrix);
    output.worldPos = worldPos.xyz;
    output.lightViewPos0 = mul(mul(worldPos, lightViewMatrix[0]), lightProjectionMatrix[0]);
    output.lightViewPos1 = mul(mul(worldPos, lightViewMatrix[1]), lightProjectionMatrix[1]);
    output.lightViewPos2 = mul(mul(worldPos, lightViewMatrix[2]), lightProjectionMatrix[2]);

    float hL = SampleHeight(tex + float2(-uvStep, 0.0f));
    float hR = SampleHeight(tex + float2(uvStep, 0.0f));
    float hD = SampleHeight(tex + float2(0.0f, -uvStep));
    float hU = SampleHeight(tex + float2(0.0f, uvStep));

    float dhdx = (hR - hL) / (2.0f * cellSize);
    float dhdz = (hU - hD) / (2.0f * cellSize);

    float3 n = normalize(float3(-dhdx, 1.0f, -dhdz));

    output.position = mul(position, worldMatrix);
    output.position = mul(output.position, viewMatrix);
    output.position = mul(output.position, projectionMatrix);

    output.tex = tex;
    output.islandHeight = heightMap.SampleLevel(heightMapSampler, tex, 0).r;
    output.tessLevel = (input.edges[0] + input.edges[1] + input.edges[2] + input.edges[3]) * 0.25f;

    output.normal = normalize(mul(n, (float3x3) worldMatrix));

    return output;
}
