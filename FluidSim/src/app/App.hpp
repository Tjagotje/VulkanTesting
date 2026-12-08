#include "renderEngine/RenderEngine.hpp"
#include "vulkanEngine/VulkanEngine.hpp"

namespace FluidSim {

class App {
public:
    App();
    ~App() = default;
    
    void run();

private:
    VulkanEngine vulkanEngine;
    RenderEngine renderEngine;
};

}