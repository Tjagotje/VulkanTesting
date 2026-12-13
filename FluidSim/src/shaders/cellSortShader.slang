#define SLICES 20
#define NUM_BUCKETS (SLICES*SLICES*SLICES)
#define GROUPSIZE 256
#define L 60000

#define NUM_GROUPS ((L + GROUPSIZE - 1)/GROUPSIZE)

[[vk::binding(0,0)]] RWStructuredBuffer<uint> newCells; // L
[[vk::binding(1,0)]] RWStructuredBuffer<uint> histogram; // NUM_BUCKETS * NUM_GROUPS
[[vk::binding(2,0)]] RWStructuredBuffer<uint> offsets; // NUM_BUCKETS * NUM_GROUPS
[[vk::binding(3,0)]] RWStructuredBuffer<uint> sortedIndices; // L

[[vk::binding(4,0)]] RWStructuredBuffer<uint> cells; // L
[[vk::binding(5,0)]] RWStructuredBuffer<uint> finalOffsets; // NUM_BUCKETS; 

[[vk::binding(6,0)]] RWStructuredBuffer<float4> inBufs[3]; // pos, vel, acc
[[vk::binding(7,0)]] RWStructuredBuffer<float4> outBufs[3];


[shader("compute")]
[numthreads(GROUPSIZE, 1, 1)]
void buildHistogram(
    uint3 groupID : SV_GroupID,
    uint3 threadID : SV_GroupThreadID,
    uint3 dispatchID : SV_DispatchThreadID
) {
    uint tid = threadID.x;
    uint i = dispatchID.x;
    uint g = groupID.x;

    if (i < L) {
        float3 pos = inBufs[0][i].xyz;

        uint3 bucket = uint3(clamp((pos + 1.0f) / 2 * SLICES, 0.0, float(SLICES-1)));

        uint key = bucket.x + SLICES * bucket.y + SLICES*SLICES * bucket.z;
        newCells[i] = key;
        InterlockedAdd(histogram[key], 1);
    }
}

groupshared uint scanData[NUM_BUCKETS];

[shader("compute")]
[numthreads(GROUPSIZE, 1, 1)]
void computeOffsets(uint3 threadID : SV_GroupThreadID) {
    uint tid = threadID.x;

    for (uint b = tid; b < NUM_BUCKETS; b += GROUPSIZE)
        scanData[b] = histogram[b];
    GroupMemoryBarrierWithGroupSync();

    if (tid == 0) {
        uint sum = 0;
        for (uint b = 0; b < NUM_BUCKETS; ++b) {
            uint count = scanData[b];
            scanData[b] = sum;
            sum += count;
        }
        finalOffsets[NUM_BUCKETS] = sum;
    }
    GroupMemoryBarrierWithGroupSync();

    for (uint b = tid; b < NUM_BUCKETS; b += GROUPSIZE) {
        finalOffsets[b] = scanData[b];
        offsets[b] = scanData[b];   // scratch copy for scatter
    }
}


[shader("compute")]
[numthreads(GROUPSIZE, 1, 1)]
void scatter(
    uint3 groupID : SV_GroupID,
    uint3 threadID : SV_GroupThreadID,
    uint3 dispatchID : SV_DispatchThreadID
) {
    uint tid = threadID.x;
    uint i   = dispatchID.x;
    uint g   = groupID.x;

    if (i < L) {
        uint key = newCells[i];

        uint dst;
        InterlockedAdd(offsets[key], 1, dst);

        sortedIndices[dst] = i;
    }
}

[shader("compute")]
[numthreads(GROUPSIZE, 4, 1)]
void permute(uint3 threadID : SV_GroupThreadID, uint3 dispatchID : SV_DispatchThreadID)
{
    uint i = dispatchID.x;
    uint j = threadID.y;

    if (j < 3){

        while(i < L){
            uint src = sortedIndices[i];
            outBufs[j][i] = inBufs[j][src];

            i += GROUPSIZE;
        }

    } else {
        while(i < L){
            uint src = sortedIndices[i];
            cells[i] = newCells[src];
            i += GROUPSIZE;
        }
    }


}

