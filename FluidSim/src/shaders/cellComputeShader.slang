#define NUM_BUCKETS 64
#define GROUPSIZE 256
#define NUM_GROUPS ((L + GROUPSIZE - 1)/GROUPSIZE)
#define L 20000


StructuredBuffer<uint> keys;
RWStructuredBuffer<uint> histogram; // TODO
RWStructuredBuffer<uint> offsets; // TODO
RWStructuredBuffer<uint> sortedIndices;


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
        uint key = keys[i];

        // Obtain unique position within this group's bucket
        uint rank;
        InterlockedAdd(localCount[key], 1, rank);

        // Global destination
        uint dst = offsets[key * NUM_GROUPS + g] + rank;

        sortedIndices[dst] = i;
    }
}


