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

struct InputType
{
    float4 position : POSITION;
    float2 tex : TEXCOORD0;
};

struct OutputType
{    
    float4 position : SV_POSITION;
};


OutputType main(InputType input)
{
    OutputType output;
    
    float height = heightMap.SampleLevel(heightMapSampler, input.tex, 0).r * heightScale;
    input.position.y += height;
    
    output.position = mul(input.position, worldMatrix);
    output.position = mul(output.position, lightView);
    output.position = mul(output.position, lightProjectionMatrix);
    
    return output;
}
