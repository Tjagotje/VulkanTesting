#include "HT.hpp"

#include <GLFW/glfw3.h>
#include <glm/ext/matrix_transform.hpp>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>

#include <chrono>

void HelloTriangle::run() {
    initWindow();
    initVulkan();
    mainLoop();
    cleanup();
}

void HelloTriangle::mainLoop() {

    constexpr float ANGLE = 1.5f;

    using clock = std::chrono::steady_clock;
    auto fpsLastTime = clock::now();
    auto frameLastTime = clock::now();
    std::chrono::duration<float> elapsed;
    int frameCount = 0;


    while(!glfwWindowShouldClose(window)) {
        bool move_light = true;

        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            rot -= ANGLE * elapsed.count();
        }
        else if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            rot += ANGLE * elapsed.count();
        }
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            dist -= 2.0 * ANGLE * elapsed.count();
        } else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            dist += 2.0 * ANGLE * elapsed.count();
        }

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
            move_light = false;
        }

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
            height += ANGLE * elapsed.count();
        } else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
            height -= ANGLE * elapsed.count();
        }

        eye_pos = dist * glm::vec3(glm::cos(rot) * 2.0f, glm::sin(rot) * 2.0f, height);

        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
            break;
        }

        drawFrame();

        // std::this_thread::sleep_for(std::chrono::milliseconds(10));
        // FPS counter
        ++frameCount;
        auto now = clock::now();
        elapsed = now - frameLastTime;

        if(move_light){
            glm::mat4 light_rot = glm::rotate(glm::mat4(1.0f), 0.25f * elapsed.count(), glm::vec3(0, 0, 1.0));
            light_pos = glm::vec3(light_rot * glm::vec4(light_pos, 1.0f));
        }
        frameLastTime = now;

        std::chrono::duration<double> elapsedFPS = now - fpsLastTime;
        if (elapsedFPS.count() >= 1.0) {
            double fps = frameCount / elapsedFPS.count();
            std::printf("FPS: %.1f (%.2f ms/frame)\n", fps, 1000.0 / fps);

            std::string title = "Hello Triangle - " + std::to_string(static_cast<int>(fps + 0.5)) + " FPS";
            glfwSetWindowTitle(window, title.c_str());

            frameCount = 0;
            fpsLastTime = now;

            std::cout << "eye_pos = " << eye_pos.x << ", " << eye_pos.y << ", " << eye_pos.z << std::endl;
            std::cout << "light_pos = " << light_pos.x << ", " << light_pos.y << ", " << light_pos.z << std::endl;

        }
    }

    device.waitIdle();
}


void HelloTriangle::drawFrame() {
    
    auto fenceResult = device.waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);
    if (fenceResult != vk::Result::eSuccess) {
        throw std::runtime_error("failed to wait for fence!");
    }
    device.resetFences(*inFlightFences[frameIndex]);

    auto [result, imageIndex] = swapChain.acquireNextImage(
        UINT64_MAX,
        *presentCompleteSemaphores[frameIndex],
        nullptr
    );

    shadowProj = glm::perspective(
        glm::radians(40.0f),
        static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height),
        0.2f, 20.0f);

    viewProj = glm::perspective(
        glm::radians(45.0f),
        static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height),
        0.1f, 40.0f);

    recordShadowCommandBuffer(imageIndex);

    recordCommandBuffer(imageIndex);

    updateUniformBuffer(frameIndex);

    vk::PipelineStageFlags waitDestinationStageMask( vk::PipelineStageFlagBits::eColorAttachmentOutput );
    const vk::SubmitInfo submitInfo{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*presentCompleteSemaphores[frameIndex],
        .pWaitDstStageMask  = &waitDestinationStageMask,
        .commandBufferCount = 1,
        .pCommandBuffers    = &*commandBuffers[frameIndex],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores  = &*renderFinishedSemaphores[imageIndex]
    };

    queue.submit(submitInfo, *inFlightFences[frameIndex]);

    const vk::PresentInfoKHR presentInfoKHR {
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*renderFinishedSemaphores[imageIndex],
        .swapchainCount     = 1,
        .pSwapchains        = &*swapChain,
        .pImageIndices      = &imageIndex
    };

    result = queue.presentKHR(presentInfoKHR);

    frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}

void HelloTriangle::cleanup() {
    glfwDestroyWindow(window);
    glfwTerminate();
}


