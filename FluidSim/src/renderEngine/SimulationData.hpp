#pragma once

#include "memory/Buffer.hpp"

namespace FluidSim {

struct SimulationData {
    // MAX_FRAMES_IN_FLIGHT + 2 (tempA & tempB)
    std::vector<Buffer> spherePos;
    std::vector<Buffer> sphereVel;
    std::vector<Buffer> sphereAcc;
    Buffer cells;
    Buffer offsets;
    uint32_t sphere_count;
};

}