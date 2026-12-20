// Vertex shader of the tessellated terrain (main pass AND shadow depth pass).
// With tessellation the vertex shader only forwards the control points of each patch: the real work
// (height map displacement, normals, light space positions) moved to the domain shader.

struct InputType
{
    float4 position : POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
};

struct OutputType
{
    float3 position : POSITION;
    float2 tex : TEXCOORD0;
};

OutputType main(InputType input)
{
    OutputType output;
    output.position = input.position.xyz;
    output.tex = input.tex;
    return output;
}
