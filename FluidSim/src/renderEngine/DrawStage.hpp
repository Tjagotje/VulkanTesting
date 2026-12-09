#pragma once

#include "RenderStage.hpp"

namespace FluidSim {

class DrawStage : public RenderStage {
public:
    DrawStage(const vk::raii::Device &device);
    void record(vk::raii::CommandBuffer &cmd) override;
    void resize(vk::Extent2D ext) override;
private:
    void createPipeline(const vk::raii::Device &device);
};

}