cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
    matrix lightViewMatrix[3]; 
    matrix lightProjectionMatrix[3];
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
};


OutputType main(InputType input)
{
    OutputType output;
    
    float4 worldPos = mul(input.position, worldMatrix);
    
    output.worldPos = worldPos.xyz;
    
    output.lightViewPos0 = mul(mul(worldPos, lightViewMatrix[0]), lightProjectionMatrix[0]);
    output.lightViewPos1 = mul(mul(worldPos, lightViewMatrix[1]), lightProjectionMatrix[1]);
    output.lightViewPos2 = mul(mul(worldPos, lightViewMatrix[2]), lightProjectionMatrix[2]);
    
    output.position = mul(worldPos, viewMatrix);
    output.position = mul(output.position, projectionMatrix);
    
    output.tex = input.tex;
    output.normal = normalize(mul(input.normal, (float3x3) worldMatrix));
    
    return output;
}