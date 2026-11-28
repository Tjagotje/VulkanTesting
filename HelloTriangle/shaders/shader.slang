struct VSInput {
    float3 inPos;
    float2 inTexCoord;
};

struct PushData {
    float4x4 viewproj;
    float4x4 lightVP;
    float4 lightWorldPos;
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
    float distance;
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

    output.distance = length(worldPosition.xyz - pc.lightWorldPos.xyz);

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
float4 fragMain(VSOutput vertIn) : SV_Target
{
    float4 texColor = tex.Sample(vertIn.texCoord); 

    float3 proj = vertIn.lightPosition.xyz / vertIn.lightPosition.w;
    float2 uv = proj.xy * 0.5 + 0.5;
    float depth = proj.z;

    float r = length(proj.xy) * 1.1;
    float inner = 0.0;
    float outer = 1.0;
    float spot = 1.0 - smoothstep(inner, outer, r);

    if (vertIn.lightPosition.w <= 0.0 || depth < 0.0 || depth > 1.0)
        spot = 0.0;

    float shadow = 0.0;
    if (depth >= 0.0 && depth <= 1.0)
    {
        shadow = shadowPCF(uv, depth, vertIn.pos.xy);
    }

    float decay = 4.0 / (1.0 + 0.04 * vertIn.distance * vertIn.distance);


    float ambient = 0.02;
    float light = ambient + (1.0 - ambient) * spot * shadow * decay;

    return texColor * float4(light, light, light, 1.0);
}

static const float2 poissonDisk[16] = {
    float2( 0.0, 0.0),
    float2( 0.94558609, -0.76890725),
    float2(-0.09418410, -0.92938870),
    float2( 0.34495938,  0.29387760),
    float2(-0.91588581,  0.45771432),
    float2(-0.81544232, -0.87912464),
    float2(-0.38277543,  0.27676845),
    float2( 0.97484398,  0.75648379),
    float2( 0.44323325, -0.97511554),
    float2( 0.53742981, -0.47373420),
    float2(-0.26496911, -0.41893023),
    float2( 0.79197514,  0.19090188),
    float2(-0.24188840,  0.99706507),
    float2(-0.81409955,  0.91437590),
    float2( 0.19984126,  0.78641367),
    float2( 0.14383161, -0.14100790)
};


float shadowPCF(float2 uv, float depth, float2 pixel)
{
    float w, h;
    shadowSampler.GetDimensions(w, h);
    float2 texel = 1.0 / float2(w, h);

    float n = frac(sin(dot(pixel, float2(12.9898, 78.233))) * 43758.5453);
    float theta = n * 6.2831853;
    float c = cos(theta), s = sin(theta);

    //return theta;

    float sum = 0.0;

    for(int i = 0; i < 16; i++){
        float2 p = 2.0 * poissonDisk[i];
        p = float2(c * p.x - s * p.y, s * p.x + c*  p.y );
        sum += shadowSampler.SampleCmpLevelZero(uv + p * texel, depth);
    }

    return sum / 16;
}