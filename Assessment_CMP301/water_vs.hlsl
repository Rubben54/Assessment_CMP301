// water_vs.hlsl
cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
};
cbuffer WaterBuffer : register(b1)
{
    float4 wave;
    float4 look;
    float4 river;
    float4 sunDir;
    float4 camPos;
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
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float3 worldPos : TEXCOORD1;
};


OutputType main( InputType input )
{
    OutputType output;
    input.position.w = 1.0f;
    
    float4 world = mul(input.position, worldMatrix);
    float3 n = float3(0.0f, 1.0f, 0.0f);

    if (look.z < 0.5f)   
    {
        float A = wave.y, k = wave.z, w = wave.w, t = wave.x;
        float2 dir1 = normalize(float2(1.0f, 0.3f));
        float2 dir2 = normalize(float2(-0.4f, 1.0f));
        float p1 = k * dot(dir1, world.xz) + w * t;
        float p2 = 2.1f * k * dot(dir2, world.xz) + 1.7f * w * t;

        world.y += A * (sin(p1) + 0.5f * sin(p2));

        float2 slope = A * k * dir1 * cos(p1) + 0.5f * A * 2.1f * k * dir2 * cos(p2);
        n = normalize(float3(-slope.x, 1.0f, -slope.y));
    }

    output.worldPos = world.xyz;
    output.position = mul(mul(world, viewMatrix), projectionMatrix);
    output.tex = input.tex;
    output.normal = n;
    
    return output;
}