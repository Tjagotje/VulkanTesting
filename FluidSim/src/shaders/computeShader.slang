struct PushData {
    float4* spherePos;
    float4* sphereVel;
    float dt;
    uint sphere_count;
};

// static const float R = 0.015;
static const float G = 100.0;
static const float f0 = 15.0;

static const float sigma = 0.04;
static const float S6 = (sigma*sigma*sigma) * (sigma*sigma*sigma);
static const float S12 = S6 * S6;


[[vk::push_constant]] ConstantBuffer<PushData> pd;

[[vk::binding(0,0)]] RWStructuredBuffer<float4> prevPos;
[[vk::binding(1,0)]] RWStructuredBuffer<float4> nextPos;
[[vk::binding(2,0)]] RWStructuredBuffer<float4> prevVel;
[[vk::binding(3,0)]] RWStructuredBuffer<float4> nextVel;
[[vk::binding(4,0)]] RWStructuredBuffer<float4> prevAcc;
[[vk::binding(5,0)]] RWStructuredBuffer<float4> nextAcc;


// start with 64 threads

[shader("compute")]
[numthreads(64,1,1)]
void computePos(uint3 threadId : SV_DispatchThreadID) {
    uint id = threadId.x;
    float dt = pd.dt;

    if (id >= pd.sphere_count)
        return;

    float3 pos = prevPos[id].xyz;
    float3 vel = prevVel[id].xyz;
    float3 acc = prevAcc[id].xyz;

    // Velocity Verlet
    // (1) update pos
    // (2) calc new acc
    // (3) update vel

    // (1)
    float3 newPos = pos + vel * dt + 0.5 * acc * dt * dt;

    // check bounce
    bool3 outside = abs(newPos.xyz) > 1.0;
    newPos.xyz += select(outside, 2*(sign(newPos.xyz) - newPos.xyz), 0.0);

    nextPos[id].xyz = newPos;
}

[shader("compute")]
[numthreads(64,1,1)]
void computeAcc(uint3 threadId : SV_DispatchThreadID){
    uint id = threadId.x;
    float dt = pd.dt;

    if (id >= pd.sphere_count)
        return;

    float3 oldPos = prevPos[id].xyz;
    float3 pos = nextPos[id].xyz;
    float3 vel = prevVel[id].xyz;
    float3 acc = prevAcc[id].xyz;

    float3 newAcc = float3(0.0, 0.0, -G);
    newAcc -= dt * vel;
    for (uint i = 0; i < pd.sphere_count - 1; i++){
        uint j = i + (i >= id);
        float3 dr = pos.xyz - nextPos[j].xyz;
        float invrsq = rcp(dot(dr, dr) + 0.00001);
        float Dr6 = S6 * invrsq * invrsq * invrsq;
        float Dr12 = Dr6 * Dr6;
        newAcc += f0 * invrsq * ( 2 * Dr12 - Dr6 ) * dr;
    }

    nextAcc[id].xyz = newAcc;

    // (3)

    float3 newVel = vel + 0.5 * (acc + newAcc) * dt;
    // bounce
    bool3 outside = abs(oldPos + vel * dt + 0.5 * acc * dt * dt) > 1.0;
    newVel -= select(outside, 1.5 *  newVel, 0.0);
    
    nextVel[id].xyz = newVel;

}
