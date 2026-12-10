#include "App.hpp"
#include "renderEngine/RenderEngine.hpp"

#include <iostream>

#include <GLFW/glfw3.h>
#include <chrono>
#include <thread>

const uint32_t sphere_count = 10000;
float delta_frame = 0.01;

namespace FluidSim {

App::App()
    : renderEngine(vulkanEngine, sphere_count)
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

        renderEngine.drawFrame(vulkanEngine.frameIndex(), delta_frame);
        vulkanEngine.increaseFrameIndex();

        frameCount++;


        //std::this_thread::sleep_for(std::chrono::milliseconds(3));

        if ((frameCount % 50) == 0) {
            auto now = clock::now();
            std::chrono::duration<double> elapsed = now - lastFrameTime;
            delta_frame = elapsed.count() / 50;
            lastFrameTime = now;

            float fps = 1 / delta_frame;
            std::cout << "FPS = " << fps << std::endl;

            std::string title = "Rendering "
                + std::to_string(sphere_count)
                + " spheres @ "
                + std::to_string(static_cast<int>(fps+0.5))
                + " FPS";
            glfwSetWindowTitle(window, title.c_str());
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
