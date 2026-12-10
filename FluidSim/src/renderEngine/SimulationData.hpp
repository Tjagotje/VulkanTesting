#pragma once

#include "memory/Buffer.hpp"

namespace FluidSim {

struct SimulationData {
    std::vector<Buffer> spherePos;
    std::vector<Buffer> sphereVel;
    std::vector<Buffer> sphereAcc;
    uint32_t sphere_count;
};

}