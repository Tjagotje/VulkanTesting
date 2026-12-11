#include "CellSortStage.hpp"

namespace FluidSim {

CellSortStage::CellSortStage(
    const VulkanEngine& vulkan,
    const SimulationData& simData,
    uint32_t MAX_FRAMES_IN_FLIGHT
) : RenderStage(vulkan, simData)
  , MAX_FRAMES_IN_FLIGHT(MAX_FRAMES_IN_FLIGHT)
{
    createDescriptorSetLayout();

    shaderModule = readShader(
        vulkan.device(),
        "src/shaders/cellSortShader.spv"
    );
}

}