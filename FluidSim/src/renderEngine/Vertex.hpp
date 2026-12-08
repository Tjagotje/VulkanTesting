#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <vulkan/vulkan_raii.hpp>

#include <array>
#include <cmath>
#include <vector>

struct Vertex{
    glm::vec3 pos;
    glm::vec3 normal;

    static vk::VertexInputBindingDescription getBindingDescription()
    {
      return {.binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex};
    }

    static std::array<vk::VertexInputAttributeDescription, 2> getAttributeDescriptions()
    {
      return {{{.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, pos)},
              {.location = 1, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, normal)}
            }};
    }

    static std::pair<std::vector<Vertex>, std::vector<uint16_t>> generateSphere(
        uint16_t stacks = 8, uint16_t slices = 16
    ) {
        std::vector<Vertex> vertices;
        std::vector<uint16_t> indices;
        vertices.reserve((stacks + 1) * (slices + 1));
        indices.reserve(6 * slices * (stacks - 1));

        for (uint16_t i = 0; i <= stacks; ++i) {
            float theta = glm::pi<float>() * i / stacks;
            for (uint16_t j = 0; j <= slices; ++j) {
                float phi = glm::two_pi<float>() * j / slices;
                glm::vec3 p{
                    std::sin(theta) * std::cos(phi),
                    std::cos(theta),
                    std::sin(theta) * std::sin(phi)
                };
                vertices.push_back({p, p});
            }
        }

        for (uint16_t i = 0; i < stacks; ++i) {
            for (uint16_t j = 0; j < slices; ++j) {
                uint16_t a = i * (slices + 1) + j;
                uint16_t b = a + slices + 1;
                uint16_t c = b + 1;
                uint16_t d = a + 1;

                if (i != 0)          indices.insert(indices.end(), {a, d, c});
                if (i != stacks - 1) indices.insert(indices.end(), {a, c, b});
            }
        }
        return {std::move(vertices), std::move(indices)};
    }
};