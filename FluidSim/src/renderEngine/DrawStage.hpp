#pragma once

#include "RenderStage.hpp"

namespace FluidSim {

class DrawStage : public RenderStage {
public:
    DrawStage();
    void record(vk::raii::CommandBuffer &cmd) override;
    void resize(vk::Extent2D ext) override;
private:
    void createPipeline(vk::raii::Device &device);
};

}