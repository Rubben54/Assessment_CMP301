cbuffer DepthBuffer : register(b0)
{
    matrix worldMatrix;
    matrix lightView;
    matrix lightProjectionMatrix;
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
};

OutputType main(InputType input)
{
    OutputType output;
    
    output.position = mul(input.position, worldMatrix);
    output.position = mul(output.position, lightView);
    output.position = mul(output.position, lightProjectionMatrix);
    
    return output;
}