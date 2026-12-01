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

struct InputType
{
    float4 position : POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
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
};

float SampleHeight(float2 uv)
{
    return heightMap.SampleLevel(heightMapSampler, uv, 0).r * heightScale;
}

OutputType main(InputType input)
{
    OutputType output;
    
    float height = SampleHeight(input.tex);
    input.position.y += height;
    
    float4 worldPos = mul(input.position, worldMatrix);
    output.worldPos = worldPos.xyz;
    output.lightViewPos0 = mul(mul(worldPos, lightViewMatrix[0]), lightProjectionMatrix[0]);
    output.lightViewPos1 = mul(mul(worldPos, lightViewMatrix[1]), lightProjectionMatrix[1]);
    output.lightViewPos2 = mul(mul(worldPos, lightViewMatrix[2]), lightProjectionMatrix[2]);
    
    float hL = SampleHeight(input.tex + float2(-uvStep, 0.0f));
    float hR = SampleHeight(input.tex + float2(uvStep, 0.0f));
    float hD = SampleHeight(input.tex + float2(0.0f, -uvStep));
    float hU = SampleHeight(input.tex + float2(0.0f, uvStep));
    
    float dhdx = (hR - hL) / (2.0f * cellSize);
    float dhdz = (hU - hD) / (2.0f * cellSize);
    
    float3 n = normalize(float3(-dhdx, 1.0f, -dhdz));
    
    output.position = mul(input.position, worldMatrix);
    output.position = mul(output.position, viewMatrix);
    output.position = mul(output.position, projectionMatrix);
    
    output.tex = input.tex;
    output.islandHeight = heightMap.SampleLevel(heightMapSampler, input.tex, 0).r;
    
    output.normal = normalize(mul(n, (float3x3) worldMatrix));
    
    return output;
}
