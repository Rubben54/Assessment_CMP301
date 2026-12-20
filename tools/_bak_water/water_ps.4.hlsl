// water_ps.hlsl
Texture2D waterTex : register(t0);
Texture2D heightMap : register(t1);
SamplerState sampler0 : register(s0);

cbuffer WaterBuffer : register(b0)
{
    float4 wave;
    float4 look;
    float4 river;
    float4 sunDir;
    float4 camPos;
};

struct InputType
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float3 worldPos : TEXCOORD1;
};

float4 main(InputType input) : SV_TARGET
{
    float alpha = look.x;
    float3 colour;

    if (look.z < 0.5f)   
    {
        float4 map = heightMap.Sample(sampler0, input.tex);
        float h = map.r;

        if (h < 0.02f)                  // same sea-level cut as the terrain
            discard;
        if (input.worldPos.z < river.z)  // the river stops where the waterfall starts
            discard;
        bool inRiver = map.g > 0.9f;    // river bed (mud mask), so the water reaches the lip of the island
        if (!inRiver && river.x - h > river.y)
            discard;

        float2 uv = input.tex * look.y + wave.x * wave.w * float2(0.08f, 0.05f);
        float3 albedo = waterTex.Sample(sampler0, uv).rgb;

        float3 n = normalize(input.normal);
        float3 L = -normalize(sunDir.xyz);
        float3 V = normalize(camPos.xyz - input.worldPos);
        float3 H = normalize(L + V);
        float diffuse = saturate(dot(n, L));
        float spec = pow(saturate(dot(n, H)), sunDir.w);

        colour = albedo * (0.4f + 0.6f * diffuse) + spec;
    }
    else 
    {
        float2 uv = float2(input.tex.x * 3.0f, input.tex.y * 2.0f + wave.x * wave.w);
        float3 albedo = waterTex.Sample(sampler0, uv).rgb;
        colour = lerp(albedo * 0.8f, float3(1.0f, 1.0f, 1.0f), 0.15f);   // same brightness as the river, only a little foam
        alpha *= smoothstep(0.0f, 0.5f, input.tex.y);
    }

    return float4(colour * alpha, alpha);
}