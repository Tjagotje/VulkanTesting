struct VertexInput
{
    float3 pos : POSITION;
    float3 normal : NORMAL;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float3 normal : TEXCOORD0;
};

struct PushData {
    float4x4 viewproj;
};

[[vk::push_constant]] ConstantBuffer<PushData> pc;

[shader("vertex")]
VertexOutput vertMain(VertexInput input)
{
    VertexOutput output;
    output.position = mul(pc.viewproj, float4(input.pos, 1.0));
    output.normal = mul(pc.viewproj, float4(input.normal, 1.0)).xyz;
    return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput input) : SV_Target0
{
    float3 color = normalize(input.normal) * 0.5 + 0.5;
    return float4(color, 1.0);
}