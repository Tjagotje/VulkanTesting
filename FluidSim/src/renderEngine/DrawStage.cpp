#include "DrawStage.hpp"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <iostream>

namespace FluidSim {

DrawStage::DrawStage() {
    createPipeline();

}

void DrawStage::record(vk::raii::CommandBuffer &cmd) {
    std::cout << "Draw stage!" << std::endl;
}

void DrawStage::resize(vk::Extent2D ext){
    // TODO
}

void DrawStage::createPipeline(vk::raii::Device& device) {
    // Shaders
    vk::raii::ShaderModule shaderModule = readShader(
        device,
        "shaders/slang.spv"
    );

    vk::PipelineShaderStageCreateInfo shaderStages[] = {
        {
            .stage = vk::ShaderStageFlagBits::eVertex,
            .module = shaderModule,
            .pName = "vertMain"
        },
        {
            .stage = vk::ShaderStageFlagBits::eFragment,
            .module = shaderModule,
            .pName = "fragMain"
        }
    };

    // Dynamical viewport & scissor (and more??)

    // Input data

    // assemble topology

    // rasterization

    // Multisampling (??)

    // Color blending (off)

    // pusconstants & layout

    // depthstencil

    // pipelinecreateinfo, rendercreateinfo

    

}



}