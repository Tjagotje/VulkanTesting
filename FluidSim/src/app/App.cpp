#include "App.hpp"
#include "renderEngine/RenderEngine.hpp"

#include <iostream>

#include <GLFW/glfw3.h>
#include <chrono>
#include <thread>

namespace FluidSim {

App::App()
    : renderEngine(vulkanEngine, 10)
{
    // and now what?    
}


void App::run() {

    // Main loop
    GLFWwindow* window = vulkanEngine.window();

    using clock = std::chrono::steady_clock;
    auto lastFrameTime = clock::now();
    int frameCount = 0;

    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
            break;
        }

        renderEngine.drawFrame(vulkanEngine.frameIndex());
        vulkanEngine.increaseFrameIndex();

        frameCount++;


        std::this_thread::sleep_for(std::chrono::milliseconds(3));

        if ((frameCount % 300) == 0) {
            auto now = clock::now();
            std::chrono::duration<double> elapsed = now - lastFrameTime;
            double fps = 300 / elapsed.count();
            lastFrameTime = now;

            std::cout << "FPS = " << fps << std::endl;
        }
    }
}

}





// in HT:
// wait for Fence from previous Frame
// Shadows:
// cmd.begin(), transition image layout, .... clear, pipeline, bindBuffers, pushConstants, drawIndexed, endRender...
// graphics
// transition images..., blabla, pushDescriptorSet, endRendering, transition to PresentSrcKHR, cmd.end()
