#define NUM_BUCKETS 64
#define GROUPSIZE 256
#define NUM_GROUPS ((L + GROUPSIZE - 1)/GROUPSIZE)
#define L 20000

[[vk::binding(0,0)]] RWStructuredBuffer<uint> cells; // L
[[vk::binding(1,0)]] RWStructuredBuffer<uint> histogram; // NUM_BUCKETS * NUM_GROUPS
[[vk::binding(2,0)]] RWStructuredBuffer<uint> offsets; // NUM_BUCKETS * NUM_GROUPS
[[vk::binding(3,0)]] RWStructuredBuffer<uint> sortedIndices; // L

[[vk::binding(4,0)]] RWStructuredBuffer<float4> inBufs[3]; // pos, vel, acc
[[vk::binding(5,0)]] RWStructuredBuffer<float4> outBufs[3];


groupshared uint localHist[NUM_BUCKETS];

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

    for (uint b = tid; b < NUM_BUCKETS; b += GROUPSIZE)
        localHist[b] = 0;

    GroupMemoryBarrierWithGroupSync();

    if (i < L) {
        uint key = 0; // TODO calculate cell

        InterlockedAdd(localHist[key], 1);
    }

    GroupMemoryBarrierWithGroupSync();

    for (uint b = tid; b < NUM_BUCKETS; b += GROUPSIZE)
        histogram[b * NUM_GROUPS + g] = localHist[b];
}

[shader("compute")]
[numthreads(1,1,1)]
void computeOffsets() {
    uint sum = 0;

    for (uint k = 0; k < NUM_BUCKETS * NUM_GROUPS; ++k) {
        offsets[k] = sum;
        sum += histogram[k];
    }
}

groupshared uint localCount[NUM_BUCKETS];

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

    // Initialise local counters
    for (uint b = tid; b < NUM_BUCKETS; b += GROUPSIZE)
        localCount[b] = 0;

    GroupMemoryBarrierWithGroupSync();

    if (i < L) {
        uint key = cells[i];

        // Obtain unique position within this group's bucket
        uint rank;
        InterlockedAdd(localCount[key], 1, rank);

        // Global destination
        uint dst = offsets[key * NUM_GROUPS + g] + rank;

        sortedIndices[dst] = i;
    }
}

[shader("compute")]
[numthreads(GROUPSIZE, 3, 1)]
void permute(uint3 threadID : SV_GroupThreadID, uint3 dispatchID : SV_DispatchThreadID)
{
    uint i = dispatchID.x;
    if (i >= L) return;

    uint j = threadID.y;

    uint src = sortedIndices[i];

    outBufs[j][i] = inBufs[j][i];
}

