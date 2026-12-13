struct PushData {
    float dt;
    uint sphere_count;
};


#define SLICES 20
#define GROUPSIZE 64

static const float G = 10.0;

static const float sigma = 0.05;
static const float S6 = (sigma*sigma*sigma) * (sigma*sigma*sigma);
static const float S12 = S6 * S6;

static const float f0 = 2.0 * sigma / 0.06;

static const float MIN_R2 = 0.39 * sigma * sigma;


[[vk::push_constant]] ConstantBuffer<PushData> pd;

[[vk::binding(0,0)]] RWStructuredBuffer<float4> prevPos;
[[vk::binding(1,0)]] RWStructuredBuffer<float4> nextPos;
[[vk::binding(2,0)]] RWStructuredBuffer<float4> prevVel;
[[vk::binding(3,0)]] RWStructuredBuffer<float4> nextVel;
[[vk::binding(4,0)]] RWStructuredBuffer<float4> prevAcc;
[[vk::binding(5,0)]] RWStructuredBuffer<float4> nextAcc;

[[vk::binding(6,0)]] RWStructuredBuffer<uint32_t> cells;
[[vk::binding(7,0)]] RWStructuredBuffer<uint32_t> offsets;


// start with 64 threads

[shader("compute")]
[numthreads(GROUPSIZE,1,1)]
void computePos(uint3 dispatchID : SV_DispatchThreadID) {
    uint id = dispatchID.x;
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

// Kinda inefficient, but easier as it does not require atomics.

static const int3 cellNeighbours[27] = {
    {1,0,0}, {0,1,0}, {0,0,1},
    {1,1,0}, {1,0,1}, {0,1,1},
    {1,-1,0}, {1,0,-1}, {0,1,-1},
    {1,1,-1}, {1,-1,1}, {-1,1,1},
    {1,1,1},
    {-1,0,0}, {0,-1,0}, {0,0,-1},
    {-1,-1,0}, {-1,0,-1}, {0,-1,-1},
    {-1,1,0}, {-1,0,1}, {0,-1,1},
    {-1,-1,1}, {-1,1,-1}, {1,-1,-1},
    {-1,-1,-1},
    {0,0,0}
};

[shader("compute")]
[numthreads(GROUPSIZE,1,1)]
void computeAcc(uint3 dispatchID : SV_DispatchThreadID){
    uint id = dispatchID.x;
    float dt = pd.dt;

    if (id >= pd.sphere_count)
        return;

    float3 oldPos = prevPos[id].xyz;
    float3 pos = nextPos[id].xyz;
    float3 vel = prevVel[id].xyz;
    float3 acc = prevAcc[id].xyz;

    // (2)
    float3 newAcc = float3(0.0, 0.0, -G);
    //newAcc -= dt * vel;


    uint cell = cells[id];
    int3 cellID = int3( cell % SLICES, (cell / SLICES) % SLICES, cell / (SLICES * SLICES) );

    for(int n = 0; n < 27; ++n) {
        int3 neighbour = cellID + cellNeighbours[n];
        if (all(neighbour >= 0) && all(neighbour < SLICES)){
            int neighbourID = neighbour.x + neighbour.y * SLICES + neighbour.z * SLICES * SLICES;
            uint start = offsets[neighbourID];
            uint end   = offsets[neighbourID+1];
            for(int i = start; i < end; ++i) {
                if (i == id)
                    continue;
                float3 dr = pos.xyz - nextPos[i].xyz;
                float invrsq = rcp(dot(dr, dr) + MIN_R2);
                float Dr6 = S6 * invrsq * invrsq * invrsq;
                float Dr12 = Dr6 * Dr6;
                newAcc += f0 * invrsq * ( 2 * Dr12 - Dr6 ) * dr;
            }
        }
    }

    nextAcc[id].xyz = newAcc;

    // (3)

    float3 newVel = vel + 0.5 * (acc + newAcc) * dt;
    // bounce
    bool3 outside = abs(oldPos + vel * dt + 0.5 * acc * dt * dt) > 1.0;
    newVel -= select(outside, 1.9 *  newVel, 0.0);
    
    nextVel[id].xyz = newVel;

}
