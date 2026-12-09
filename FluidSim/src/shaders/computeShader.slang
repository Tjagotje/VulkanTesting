struct PushData {
    float4* spherePos;
    float4* sphereVel;
    float dt;
    uint sphere_count;
};

static const float R = 0.02;

[[vk::push_constant]] ConstantBuffer<PushData> pd;

// start with 64 threads

[shader("compute")]
[numthreads(64,1,1)]
void computeMain(uint3 threadId : SV_DispatchThreadID) {
    uint id = threadId.x;

    if (id >= pd.sphere_count)
        return;

    float2 xyPos = pd.spherePos[id].xy;
    pd.spherePos[id] += float4(xyPos.y, -xyPos.x, 0.0, 0.0) * pd.dt;

}