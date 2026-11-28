struct VSInput {
    float3 inPos;
    float2 inTexCoord;
};

struct PushData {
    float4x4 viewproj;
    float4x4 lightVP;
    Instance* instances;
};

struct Instance {
    float4x4 model;
};

[[vk::push_constant]] ConstantBuffer<PushData> pc;
[[vk::binding(0, 0)]] Sampler2D tex;
[[vk::binding(1, 0)]] Sampler2DShadow shadowSampler;

struct VSOutput
{
    float4 pos : SV_Position;
    float2 texCoord : TEXCOORD0;
    float4 lightPosition : TEXCOORD1;
};

struct SSOutput
{
    float4 pos : SV_Position;
}

[shader("vertex")]
VSOutput vertMain(VSInput input, uint instanceID: SV_InstanceID)
{
    VSOutput output;
    float4x4 model = pc.instances[instanceID].model;

    float4 worldPosition = mul(
        model,
        float4(input.inPos, 1.0)
    );

    // Normal camera rendering.
    output.pos = mul(
        pc.viewproj,
        worldPosition
    );

    // Position as seen by the light.
    output.lightPosition = mul(
        pc.lightVP,
        worldPosition
    );

    output.texCoord = input.inTexCoord;

    return output;
}


[shader("vertex")]
SSOutput shadowMain(VSInput input, uint instanceID: SV_InstanceID) {
    SSOutput output;

    float4x4 model = pc.instances[instanceID].model;

    float4 pos = float4(input.inPos, 1.0f);
    output.pos = mul(pc.lightVP, mul(model, pos));
    return output;
}

[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_TARGET
{
    // Perspective divide: light clip space -> light NDC.
    float3 proj = vertIn.lightPosition.xyz /
                  vertIn.lightPosition.w;

    // NDC -> texture coordinates [0,1].
    float2 uv = proj.xy * 0.5 + 0.5;

    // Depth in Vulkan's NDC convention is already [0,1].
    float depth = proj.z;

    // Outside the shadow map: no shadow.
    if (uv.x < 0.0 || uv.x > 1.0 ||
        uv.y < 0.0 || uv.y > 1.0 ||
        depth < 0.0 || depth > 1.0)
    {
        return tex.Sample(vertIn.texCoord);
    }

    float bias = 0.001;

    float shadow = shadowSampler.SampleCmpLevelZero(
        uv,
        depth - bias
    );

    float4 texColor = tex.Sample(vertIn.texCoord);

    // shadow = 1: lit
    // shadow = 0: shadowed
    return texColor * float4(shadow, shadow, shadow, 1.0);
}