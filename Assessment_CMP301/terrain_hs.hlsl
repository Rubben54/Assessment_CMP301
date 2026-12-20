Texture2D heightMap : register(t0);
SamplerState heightMapSampler : register(s0);

cbuffer TessBuffer : register(b0)
{
    matrix worldMatrix;
    float4 cameraData;   // xyz = camera world position, w = 1 dynamic, 0 fixed
    float4 distances;    // x = min factor, y = max factor, z = near distance, w = far distance
    float4 extra;        // x = slope weight, y = fixed factor, z = height scale
};

struct HullInput
{
    float3 position : POSITION;
    float2 tex : TEXCOORD0;
};

struct HullOutput
{
    float3 position : POSITION;
    float2 tex : TEXCOORD0;
};

struct ConstantOutput
{
    float edges[4] : SV_TessFactor;
    float inside[2] : SV_InsideTessFactor;
};

float EdgeFactor(float3 localA, float3 localB, float2 uvA, float2 uvB)
{
    
    if (cameraData.w < 0.5)
        return extra.y;
    
    
    float uvMidX = (uvA.x + uvB.x) * 0.5;
    float uvMidY = (uvA.y + uvB.y) * 0.5;
    
    float displacedHeight = heightMap.SampleLevel(heightMapSampler, float2(uvMidX, uvMidY), 0).r * extra.z;
    
    float3 worldMid = mul(float4((localA + localB) * 0.5, 1), worldMatrix).xyz;
    float distanceToCamera = distance(worldMid + float3(0, displacedHeight, 0), cameraData.xyz);
    
    float t = saturate((distanceToCamera - distances.z) / (distances.w - distances.z));
    float factor = lerp(distances.y, distances.x, t);
    
    float hA = heightMap.SampleLevel(heightMapSampler, uvA, 0).r * extra.z;
    float hB = heightMap.SampleLevel(heightMapSampler, uvB, 0).r * extra.z;
    float hMid = heightMap.SampleLevel(heightMapSampler, float2(uvMidX, uvMidY), 0).r * extra.z;
    float curvature = abs(hA - 2.0 * hMid + hB) * extra.x;
    
    factor = factor + curvature;
    
    return clamp(factor, distances.x, distances.y);
}

ConstantOutput PatchConstantFunction(InputPatch<HullInput, 4> patch, uint patchId : SV_PrimitiveID)
{
    ConstantOutput output;

    output.edges[0] = EdgeFactor(patch[0].position, patch[1].position, patch[0].tex, patch[1].tex);
    output.edges[1] = EdgeFactor(patch[0].position, patch[3].position, patch[0].tex, patch[3].tex);
    output.edges[2] = EdgeFactor(patch[3].position, patch[2].position, patch[3].tex, patch[2].tex);
    output.edges[3] = EdgeFactor(patch[1].position, patch[2].position, patch[1].tex, patch[2].tex);

    // Inside: the larger of the two opposite edges that run in the same direction.
    output.inside[0] = max(output.edges[1], output.edges[3]);
    output.inside[1] = max(output.edges[0], output.edges[2]);

    return output;
}

[domain("quad")]
[partitioning("fractional_odd")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(4)]
[patchconstantfunc("PatchConstantFunction")]
HullOutput main(InputPatch<HullInput, 4> patch, uint pointId : SV_OutputControlPointID, uint patchId : SV_PrimitiveID)
{
    // Control point function: the control points pass through unchanged.
    HullOutput output;
    output.position = patch[pointId].position;
    output.tex = patch[pointId].tex;
    return output;
}
