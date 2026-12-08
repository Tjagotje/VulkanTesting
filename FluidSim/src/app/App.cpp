#include "App.hpp"
#include "renderEngine/RenderEngine.hpp"

#include <GLFW/glfw3.h>

namespace FluidSim {

App::App()
    : renderEngine(vulkanEngine)
{
    // and now what?    
}


void App::run() {

    // Main loop
    GLFWwindow* window = vulkanEngine.window();

    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
            break;
        }

        renderEngine.drawFrame(vulkanEngine.frameIndex());
        vulkanEngine.increaseFrameIndex();
    }
}

}





// in HT:
// wait for Fence from previous Frame
// Shadows:
// cmd.begin(), transition image layout, .... clear, pipeline, bindBuffers, pushConstants, drawIndexed, endRender...
// graphics
// transition images..., blabla, pushDescriptorSet, endRendering, transition to PresentSrcKHR, cmd.end()
