struct PushData {
    float4x4 view;
    float4x4 proj;
    float4* spherePos;
    float4* sphereVel;
};

static const float R = 0.02;
static const float RR = R * R;
static const float invR = 1 / R;

[[vk::push_constant]] ConstantBuffer<PushData> pd;

struct VSOut {
    float4 pos : SV_Position;
    float3 viewPos : VIEWPOS;
    nointerpolation float E;
    nointerpolation float3 center : CENTER;
};

[shader("vertex")]
VSOut vertMain(uint vid : SV_VertexID, uint iid : SV_InstanceID)
{
    float3 c = mul(pd.view, float4(pd.spherePos[iid].xyz, 1.0)).xyz;

    float2 corner = float2(
        ((vid & 1) == 0) ? -1.0 : 1.0,
        ((vid & 2) == 0) ? 1.0 : -1.0
    );

    float d2 = dot(c,c);
    float scale = sqrt(d2 / max(d2 - RR, 1e-6)) * sqrt(d2) / max(abs(c.z), 1e-6);
    float3 p = c + float3(corner * R * scale, 0.0);

    VSOut o;
    o.pos       = mul(pd.proj, float4(p, 1.0));
    o.viewPos   = p;
    o.center    = c;

    float4 v = pd.sphereVel[iid];
    o.E = dot(v,v);
    return o;
}

struct FSOut {
    float4 color : SV_Target;
    //float  depth : SV_DepthLessEqual;
};

static const float3 ndl_vec = normalize(float3(0.4, 0.7, 0.6));

static const float3 cold_col = float3(0.01, 0.05, 0.3);
static const float3 hot_col = float3(0.8, 0.3, 0.1);

[shader("fragment")]
FSOut fragMain(VSOut in){
    float3 dir = in.viewPos;
    float a = dot(dir, dir);
    float b = dot(dir, in.center);
    float disc = b * b - a * (dot(in.center, in.center) - RR);
    float alpha = saturate(disc / max(fwidth(disc), 1e-6));


    if (alpha <= 0.0)
        discard;

    float3 hit = dir * (b - sqrt(max(disc, 0.0))) / a;
    float3 normal = (hit - in.center) * invR;

    FSOut o;
    //o.depth = clip.z / clip.w;
    float ndl = saturate(dot(normal, ndl_vec));
    float3 c = lerp(cold_col, hot_col, 0.05 * in.E);
    o.color = float4(c * (0.01 + 0.99 * ndl), alpha);
    return o;
}